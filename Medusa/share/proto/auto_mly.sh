if [ ! -d cpp ]; then
	mkdir cpp
fi
PROTOC=/usr/bin/protoc
if [ ! -x "$PROTOC" ]; then
	PROTOC=protoc
fi
"$PROTOC" --experimental_allow_proto3_optional --cpp_out=cpp *.proto

# if [ ! -f python ]; then
# 	mkdir python
# fi
# protoc --python_out=python --cpp_out=cpp *.proto
# touch python/__init__.py