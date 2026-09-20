// -[DLWChainSocket writeData:withTimeout:tag:] @ 0x1000848a0 size=0x70
void __cdecl -[DLWChainSocket writeData:withTimeout:tag:](
        DLWChainSocket *self,
        SEL a2,
        id a3,
        double a4,
        signed __int64 a5)
{
  id v8; // x21
  DLWChainSocketTarget *v9; // x20

  v8 = objc_retain(a3);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket activeSocket](self, "activeSocket"));
  -[DLWChainSocketTarget writeData:withTimeout:tag:](v9, "writeData:withTimeout:tag:", v8, a5, a4);
  objc_release(v8);
  objc_release(v9);
}