// -[DLWChainSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:] @ 0x1000849fc size=0x88
void __cdecl -[DLWChainSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:](
        DLWChainSocket *self,
        SEL a2,
        unsigned __int64 a3,
        double a4,
        id a5,
        unsigned __int64 a6,
        signed __int64 a7)
{
  id v12; // x23
  DLWChainSocketTarget *v13; // x22

  v12 = objc_retain(a5);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket activeSocket](self, "activeSocket"));
  -[DLWChainSocketTarget readDataToLength:withTimeout:buffer:bufferOffset:tag:](
    v13,
    "readDataToLength:withTimeout:buffer:bufferOffset:tag:",
    a3,
    v12,
    a6,
    a7,
    a4);
  objc_release(v12);
  objc_release(v13);
}