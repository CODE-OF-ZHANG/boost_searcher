# parser:parser.cc
# 	g++ -o $@ $^ -std=c++11 -lboost_system -lboost_filesystem
PARSER=parser
SSVR=search_server
HTTP_SERVER=http_server
cc=g++

.PHONY:all
all:$(PARSER) $(SSVR) $(HTTP_SERVER)

$(PARSER):parser.cc
	$(cc) -o $@ $^ -std=c++11 -lboost_filesystem -lboost_system
$(SSVR):server.cc
	$(cc) -o $@ $^ -std=c++11 -ljsoncpp
$(HTTP_SERVER):http_server.cc
	$(cc) -o $@ $^ -std=c++11 -ljsoncpp
.PHONY:clean
clean:
	rm -rf $(PARSER) $(SSVR) $(HTTP_SERVER)