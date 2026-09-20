// -[DLWChainSocket startTLS:] @ 0x100082144 size=0x50
void __cdecl -[DLWChainSocket startTLS:](DLWChainSocket *self, SEL a2, id a3)
{
  id v4; // x20
  DLWChainSocketTarget *v5; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket activeSocket](self, "activeSocket"));
  -[DLWChainSocketTarget startTLS:](v5, "startTLS:", v4);
  objc_release(v4);
  objc_release(v5);
}