#include <iostream>
#include <string>
#include <hiredis/hiredis.h>
#include <csignal>
#include <thread>
#include <chrono>

volatile sig_atomic_t stop = 0;

void handler(int){
    stop = 1;
}

bool is_prime(long long num){
    if (num < 2)
        return false;
    for(long long i = 2; i <= num / i; i++){
        if (num % i == 0)
            return false;
    }
    return true;
}

int main(){
    std::signal(SIGINT, handler);
    std::signal(SIGTERM, handler);
    redisContext* ctx = redisConnect("redis",6379);
    if (ctx == nullptr){
        std::cerr << "Redis context error" << std::endl;
        return 1;
    }
    if (ctx->err != 0){
        std::cerr << ctx->errstr << std::endl;
        redisFree(ctx);
        return 1;
    }

    while (!stop){
        redisReply* reply = static_cast<redisReply*>(redisCommand(ctx, "BLPOP tasks 1"));
        
        if (reply == nullptr){        
            std::cerr << "Redis reply error (GET)" << std::endl;
            redisFree(ctx);
            return 1;
        }
        
        if (reply->type == REDIS_REPLY_NIL){
            freeReplyObject(reply);
            continue;
        }
        
        if (reply->type != REDIS_REPLY_ARRAY || reply->elements != 2){
            std::cerr << "Invalid data (GET)" << std::endl;
            freeReplyObject(reply);
            redisFree(ctx);
            return 1;
        }
        
        long long num = std::stoll(reply->element[1]->str);

        freeReplyObject(reply);

        std::string result = std::to_string(num) + ": " + (is_prime(num)? "prime" : "not prime");

        std::this_thread::sleep_for(std::chrono::seconds(1)); 
        
        reply = static_cast<redisReply*>(redisCommand(ctx, "RPUSH results %s", result.c_str()));
        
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

        std::cout << result << std::endl;

    }

    redisFree(ctx);
    return 0;
}