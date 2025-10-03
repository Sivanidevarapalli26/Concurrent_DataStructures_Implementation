# Assignment 2

Please read the assignment document carefully. When you submit your work, you should also include "report.pdf" in your repository.

All code must be compiled in Linux (for either x86-64 or ARM64). Please use and install clang (if you do not have that installed already), e.g., in Ubuntu run:

```
sudo apt-get install clang
```

Note that the code will not compile properly with gcc due to gcc's restrictions with 16-byte atomic operations for both x86-64 and ARM64. Please use only clang which supports 16-byte atomic operations for both x86-64 and ARM64! Please use a native compiler on both x86-64 and ARM64, do NOT change the CC variable in this assignment.

Run "make" to build the benchmark. Run "make test" to run the actual test.
