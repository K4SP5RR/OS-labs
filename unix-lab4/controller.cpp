#include <iostream>
#include <string>
#include <random>
#include <csignal>
#include <hiredis/hiredis.h>

volatile sig_atomic_t stop = 0;

void handler(int){
    stop = 1;
}

int main(){
    std::signal(SIGINT, handler);
    std::signal(SIGTERM, handler);

    redisContext* ctx = redisConnect("redis", 6379);

    if (ctx == nullptr){
        std::cerr << "Redis context error" << std::endl;
        return 1;
    }

    if (ctx->err != 0){
        std::cerr << ctx->errstr << std::endl;
        redisFree(ctx);
        return 1;
    }

    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<long long> dist(1, 1000000000);

    const int batch_size = 20;

    while (!stop){

        for (int i = 0; i < batch_size && !stop; i++){
            long long num = dist(gen);

            redisReply* reply = static_cast<redisReply*>(redisCommand(ctx, "RPUSH tasks %lld", num));

            if (reply == nullptr){
                std::cerr << "Redis reply error (POST)" << std::endl;
                redisFree(ctx);
                return 1;
            }

            if (reply->type != REDIS_REPLY_INTEGER){
                std::cerr << "Invalid data (POST)" << std::endl;
                freeReplyObject(reply);
                redisFree(ctx);
                return 1;
            }

            freeReplyObject(reply);
        }

        int received = 0;

        while (received < batch_size && !stop){
            redisReply* reply = static_cast<redisReply*>(redisCommand(ctx, "BLPOP results 1"));

            if (reply == nullptr){
                std::cerr << "Redis reply error (GET)" << std::endl;
                redisFree(ctx);
                return 1;
            }

            if (reply->type == REDIS_REPLY_NIL){
                freeReplyObject(reply);
                continue;
            }

            if (reply->type != REDIS_REPLY_ARRAY ||
                reply->elements != 2){
                std::cerr << "Invalid data (GET)" << std::endl;
                freeReplyObject(reply);
                redisFree(ctx);
                return 1;
            }

            std::cout << reply->element[1]->str << std::endl;

            freeReplyObject(reply);
            received++;
        }
    }

    redisFree(ctx);
    return 0;
}