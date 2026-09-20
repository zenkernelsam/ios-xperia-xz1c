// -[DLWChainSocket supportsHTTP2] @ 0x100081eb8 size=0x3c
bool __cdecl -[DLWChainSocket supportsHTTP2](DLWChainSocket *self, SEL a2)
{
  DLWChainSocketTarget *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket activeSocket](self, "activeSocket"));
  v3 = (unsigned __int8)-[DLWChainSocketTarget supportsHTTP2](v2, "supportsHTTP2");
  objc_release(v2);
  return v3;
}