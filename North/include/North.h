#pragma once

class North {
public:
    virtual int Start() = 0;
    virtual int Stop() = 0;
    virtual void UpdateValue(int group, int addr, int type, float value) = 0;
    virtual shared_ptr<Response> Set(int addr, int cmd, char* args, int len) = 0;

    bool Start();

    void Stop();

    bool UpdateValue(const std::string &resource_id, const std::string &value);

    bool NorthTimeout();

    void SetNorthTimeout(int to);

    void DeleteGroup(int group);
};
