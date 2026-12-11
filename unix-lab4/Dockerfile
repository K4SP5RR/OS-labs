FROM alpine

RUN apk add --no-cache g++ hiredis-dev

WORKDIR /app

COPY controller.cpp worker.cpp ./

RUN g++ -std=c++17 -Wall -Wextra controller.cpp -o controller -lhiredis
RUN g++ -std=c++17 -Wall -Wextra worker.cpp -o worker -lhiredis
