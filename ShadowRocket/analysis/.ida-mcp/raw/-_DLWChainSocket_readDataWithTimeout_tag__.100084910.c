// -[DLWChainSocket readDataWithTimeout:tag:] @ 0x100084910 size=0x54
void __cdecl -[DLWChainSocket readDataWithTimeout:tag:](DLWChainSocket *self, SEL a2, double a3, signed __int64 a4)
{
  DLWChainSocketTarget *v6; // x20

  v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket activeSocket](self, "activeSocket"));
  -[DLWChainSocketTarget readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
    v6,
    "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
    0,
    0,
    0,
    a4,
    a3);
  objc_release(v6);
}