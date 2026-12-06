#include <iostream>      
#include <filesystem>    
#include <fstream>       
#include <vector>        
#include <map>           
#include <string>        
#include <openssl/evp.h>  
#include <unistd.h>      
#include <cstdio>       

namespace fs = std::filesystem;

std::vector<fs::path> get_files(const fs::path& dir){
    std::vector<fs::path> list;
    if (!fs::exists(dir) ){
        perror("dir");
        return list;
    }
    if (!fs::is_directory(dir)){
        list.push_back(dir);
        return list;
    }
    for(const auto& i : fs::recursive_directory_iterator(dir)){
        if(fs::is_regular_file(i.symlink_status())){
            list.push_back(i.path());
        }
    }
    return list;
}

std::string get_hash(const fs::path& path){
    std::ifstream file(path, std::ios::binary);
    if(!file.is_open()){
        perror("open file");
        return "";
    }
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if(!ctx){
        perror("hash");
        return "";
    }
    if(EVP_DigestInit_ex(ctx, EVP_sha1(), nullptr) == 0){
        std::cerr << "Hash error\n";
        EVP_MD_CTX_free(ctx);
        return "";
    }
    char buff[4096];
    while (file){
        file.read(buff,sizeof(buff));
        if(EVP_DigestUpdate(ctx, buff, file.gcount()) == 0){
            std::cerr << "Hash error\n";
            EVP_MD_CTX_free(ctx);
            return "";
        }
    }
    if (file.bad() || !file.eof()){
        std::cerr << "Hash error\n";
        EVP_MD_CTX_free(ctx);
        return "";
    }
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int length = 0;
    if(EVP_DigestFinal_ex(ctx, hash, &length) == 0){
        std::cerr << "Hash error\n";
        EVP_MD_CTX_free(ctx);
        return "";
    }
    EVP_MD_CTX_free(ctx);
    file.close();
    return std::string(reinterpret_cast<const char*>(hash), length);
}

bool replace_link(const fs::path& orig, const fs::path& dupl){
    if (fs::equivalent(orig, dupl)){
        return true;
    }
    fs::path tmp = dupl.parent_path() / "tmplink";
    if(link(orig.c_str(), tmp.c_str()) == -1){
        perror("link");
        return false;
    }
    if(rename(tmp.c_str(), dupl.c_str()) == -1){
        perror("rename");
        unlink(tmp.c_str());
        return false;
    }
    return true;
}

int main(int argc, char* argv[]){
    std::map<std::string, fs::path> hashes;
    if(argc != 2){
        return -1;
    }
    std::vector<fs::path> list = get_files(argv[1]);
    for(const fs::path& path : list){
        std::string hash = get_hash(path);
        if (hash == ""){
            continue;
        }
        if (hashes.find(hash) == hashes.end()){
            hashes[hash] = path;
        }
        else{
            if(!replace_link(hashes[hash], path)){
                return -1;
            }
        }
    }
    return 0;

}