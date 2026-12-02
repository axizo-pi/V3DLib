#INCLUDES = -I .  -I ../../../Tools/eigen3
INCLUDES = -I ../../../../../sub/eigen3
CPPFLAGS = -std=c++14 -Ofast -DDEBUG

# Disabled warnings (except first) for Eigen3
CPPFLAGS += \
-Wno-sign-compare            \
-Wno-deprecated-declarations \
-Wno-misleading-indentation  \
-Wno-int-in-bool-context

all:
	@echo Building train and test...
	@g++ $(CPPFLAGS) -o train train.cpp $(INCLUDES)
	@g++ $(CPPFLAGS) -o test test.cpp $(INCLUDES)

clean:
	$(RM) train
	$(RM) test
