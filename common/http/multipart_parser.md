#　multipart_parser
http request在发送大量二进制数据或者包含非ascii字符的文本时，原有的application/x-www-form-urlencoded编码方式并不高效，因此诞生multipart/form-data编码方式。
multipart含义：消息体的数据由多部分part组成，part间通过boundary分隔符分隔，每个part包含元信息和数据两部分，如下：
POST http://www.example.com HTTP/1.1
Content-Type:multipart/form-data; boundary=----WebKitFormBoundaryGKCBY7qhFd3TrwA

------WebKitFormBoundaryGKCBY7qhFd3TrwA
Content-Disposition: form-data; name="text"

title
----WebKitFormBoundaryGKCBY7qhFd3TrwA
Content-Disposition: form-data; name="file"; filename="chrome.png"
Content-Type: image/png

PNG...Content of chome.png
----WebKitFormBoundaryGKCBY7qhFd3TrwA--


本模块根据该格式协议解析http request中的multipart内容，包括文件和其他内容。

根据高内聚低耦合的设计思想，将Multipart和part分开设计。


## MultiPartParser

解析整体的multipart

### MultiPartParser(const string &boundary);

调用者需事先提取http头的boundary。

### void bind(const string &totalBody);

绑定http request整体body内容，并进行解析，得到各个part内容，并转化成PartParser对象

* 返回：void

### PartParser *partParser(int index);

根据index值，提取对应的PartParser对象

* 返回：PartParser *指针

### int partCount();

获取part个数


## PartParser
解析part

### void bind(const string &partContent);
绑定part内容

* 返回：void


### string content();

获取part的内容

* 返回：内容string

### int contentSize();

获取内容长度

* 返回：内容长度

### string fileName();

* 返回：filename字段

### string name();

* 返回：name字段

### string contentType();

* 返回：contentType字段

