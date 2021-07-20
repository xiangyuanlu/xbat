#include <sys/types.h>
#include <unistd.h>
#include <utility>
#include <sys/stat.h>
#include <iostream>
#include <sstream>
#include <fstream>
#include <dirent.h>
#include <fcntl.h>
#include "file_util.h"
#include "shell_util.h"

using namespace std;

//判断文件夹或者文件是否可以访问
bool CanAccess(const string &dir) {
    if (access(dir.c_str(), F_OK) != 0) {
        return false;
    }
    return true;
}

bool mkdir(const string &dir) {
    if (CanAccess(dir)) {
        return true;
    }

    string cmd = "[ -d " + dir + " ] || mkdir -p " + dir;
    ExecCmdWithoutResult(cmd);
    return true;
}

int GetFileSize(const string &filepath) {
    ifstream in(filepath, ios::in| ios::binary);
    int l = in.tellg();
    in.seekg(0, ios::end);
    int m = in.tellg();
    in.close();
    return (m - l);
}

bool ReadFile(const string &filepath, string &content) {
    if (!CanAccess(filepath)) {
        return false;
    }
    ifstream ifile((const char*)filepath.c_str());
    ostringstream buf;
    char ch;
    while (buf && ifile.get(ch)) {
        buf.put(ch);
    }
    content = buf.str();
    return true;
}

bool WriteFile(const string &filepath, const string &content) {
    fstream out(filepath, ios::out | ios::binary);
    if (!out.is_open()) {
        return false;
    }
    out.write(content.c_str(), content.size());
    out.close();
    return true;
}

bool WriteFileAdd(const string &filepath, const string &content) {
    fstream out(filepath, ios::out | ios::binary | ios::app);
    if (!out.is_open()) {
        return false;
    }
    out.write(content.c_str(), content.size());
    out.close();
    return true;
}

void RemoveFile(const string &filepath) {
    if (!CanAccess(filepath)) {
        return;
    }
    ExecCmdWithoutResult("rm " + filepath);
}

//列出一个目录下的所有文件
void ScanDir(const char* dirname,vector<string>& files){
    if (NULL==dirname){
        return;
    }

    struct stat s;
    lstat(dirname,&s);
    if(!S_ISDIR(s.st_mode)){
        return;
    }

    struct dirent *filename;
    DIR *dir;
    dir=opendir(dirname);
    if(NULL==dir){
        return;
    }

    while((filename=readdir(dir))!=NULL){
        if(strcmp(filename->d_name,".")==0 || strcmp(filename->d_name,"..")==0){
            continue;
        }
        char wholePath[256]={0};
        sprintf(wholePath,"%s/%s",dirname,filename->d_name);
        string strFile=wholePath;
        files.push_back(strFile);
    }
    closedir(dir);
}

void MergeFile(const string &path, const string &filename, int max_count) {
    std::vector<string> vctFilePath;
    string dest_file_path = path + filename;
    string cmd = "";
    for (int i = 0; i < max_count; i++) {
        string file_path = path + filename + "-" + to_string(i);
        if (CanAccess(file_path)) {
            cmd += file_path + " ";
        }
    }

    if (cmd.size() > 0) {
        cmd = "cat " + cmd + " > " + dest_file_path;
        cout<<"MergeFile cmd:"<<cmd<<endl;
        ExecCmdWithoutResult(cmd);


        for (int i = 0; i < max_count; i++) {
            string file_path = path + filename + "-" + to_string(i);
            if (CanAccess(file_path)) {
                ExecCmdWithoutResult("rm -rf " + file_path);
            }
        }
    }
}

string CurrentDir() {
    char buffer[128];
    int i;
    int rslt = readlink("/proc/self/exe", buffer, 128);
    if (rslt < 0 || (rslt >= 128)) {
        return "";
    }
    buffer[rslt] = '\0';
    for (i = rslt; i >= 0; i--) {
        if (buffer[i] == '/') {
            buffer[i + 1] = '\0';
            break;
        }
    }

    return string(buffer);
}