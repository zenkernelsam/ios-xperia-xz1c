// -[DLWChainSocket isSecure] @ 0x1000821d8 size=0x3c
bool __cdecl -[DLWChainSocket isSecure](DLWChainSocket *self, SEL a2)
{
  DLWChainSocketTarget *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket activeSocket](self, "activeSocket"));
  v3 = (unsigned __int8)-[DLWChainSocketTarget isSecure](v2, "isSecure");
  objc_release(v2);
  return v3;
}