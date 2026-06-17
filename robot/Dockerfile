FROM ubuntu:22.04

RUN apt update && apt install -y python3 python3-pip gcc g++ libncurses5-dev openjdk-11-jdk-headless golang git

WORKDIR /app
COPY . .

# کامپایل موتور C
RUN gcc -std=c99 -Icore core/game_engine.c core/main_engine.c -o core/game_engine

# کامپایل Java (اختیاری)
RUN javac config/ConfigManager.java -d config

RUN pip3 install -r requirements.txt

CMD ["python3", "web_robot.py"]
