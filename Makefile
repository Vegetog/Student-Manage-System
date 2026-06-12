CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -g -pthread
TARGET   := student_sys
OBJS     := main.o Student.o StudentDB.o FileIO.o Logger.o

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS)

main.o:     main.cpp Student.h StudentDB.h FileIO.h Logger.h Comparators.h
Student.o:  Student.cpp Student.h
StudentDB.o: StudentDB.cpp StudentDB.h Student.h Logger.h
FileIO.o:   FileIO.cpp FileIO.h StudentDB.h Logger.h
Logger.o:   Logger.cpp Logger.h

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)
