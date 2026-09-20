// -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:] @ 0x100084964 size=0x88
void __cdecl -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
        DLWChainSocket *self,
        SEL a2,
        double a3,
        id a4,
        unsigned __int64 a5,
        unsigned __int64 a6,
        signed __int64 a7)
{
  id v12; // x23
  DLWChainSocketTarget *v13; // x22

  v12 = objc_retain(a4);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket activeSocket](self, "activeSocket"));
  -[DLWChainSocketTarget readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
    v13,
    "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
    v12,
    a5,
    a6,
    a7,
    a3);
  objc_release(v12);
  objc_release(v13);
}