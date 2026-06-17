/*
 * server.go – Lightweight TCP chat/game relay server for the robot.
 * Clients exchange JSON messages; can be used for multiplayer extension.
 */
package main

import (
    "bufio"
    "encoding/json"
    "fmt"
    "net"
    "strings"
    "sync"
)

type Message struct {
    Type string `json:"type"`   // "chat", "move", "join", "leave"
    From string `json:"from"`
    Text string `json:"text,omitempty"`
    X    int    `json:"x,omitempty"`
    Y    int    `json:"y,omitempty"`
}

type Client struct {
    conn   net.Conn
    name   string
    writer *bufio.Writer
    reader *bufio.Reader
}

var (
    clients   = make(map[*Client]bool)
    clientsMu sync.Mutex
)

func broadcast(msg Message, exclude *Client) {
    data, _ := json.Marshal(msg)
    data = append(data, '\n')
    clientsMu.Lock()
    defer clientsMu.Unlock()
    for c := range clients {
        if c == exclude { continue }
        c.writer.Write(data)
        c.writer.Flush()
    }
}

func handleClient(conn net.Conn) {
    defer conn.Close()
    c := &Client{
        conn:   conn,
        writer: bufio.NewWriter(conn),
        reader: bufio.NewReader(conn),
    }
    c.writer.WriteString("Enter name:\n"); c.writer.Flush()
    name, _ := c.reader.ReadString('\n')
    c.name = strings.TrimSpace(name)
    if c.name == "" { c.name = "Guest" }

    clientsMu.Lock()
    clients[c] = true
    clientsMu.Unlock()
    broadcast(Message{Type:"join", From:c.name, Text:"joined"}, c)

    for {
        line, err := c.reader.ReadString('\n')
        if err != nil { break }
        line = strings.TrimSpace(line)
        if line == "" { continue }
        var msg Message
        if err := json.Unmarshal([]byte(line), &msg); err != nil {
            msg = Message{Type:"chat", From:c.name, Text:line}
        }
        msg.From = c.name
        broadcast(msg, nil)
    }

    clientsMu.Lock()
    delete(clients, c)
    clientsMu.Unlock()
    broadcast(Message{Type:"leave", From:c.name, Text:"left"}, nil)
}

func main() {
    port := "9999"
    fmt.Printf("Robot server listening on :%s\n", port)
    ln, err := net.Listen("tcp", ":"+port)
    if err != nil { fmt.Println(err); return }
    defer ln.Close()
    for {
        conn, err := ln.Accept()
        if err != nil { continue }
        go handleClient(conn)
    }
}
