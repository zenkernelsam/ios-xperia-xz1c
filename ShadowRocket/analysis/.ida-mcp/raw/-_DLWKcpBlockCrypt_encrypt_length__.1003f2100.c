// -[DLWKcpBlockCrypt encrypt:length:] @ 0x1003f2100
unsigned __int64 __cdecl -[DLWKcpBlockCrypt encrypt:length:](
        DLWKcpBlockCrypt *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  size_t v7; // x21
  NSMutableData *v8; // x23
  NSMutableData *v9; // x23
  NSMutableData *v10; // x24
  void *v11; // x23
  char *v12; // x24
  __int64 v13; // x8
  unsigned __int64 v14; // x27
  int v15; // w26
  __int64 v17; // [xsp+0h] [xbp-60h] BYREF

  v7 = -[DLWKcpBlockCrypt blockSize](self, "blockSize");
  v8 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt encryptBuffer](self, "encryptBuffer"));
  objc_release(v8);
  if ( !v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v7));
    -[DLWKcpBlockCrypt setEncryptBuffer:](self, "setEncryptBuffer:", v9);
    objc_release(v9);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt encryptBuffer](self, "encryptBuffer"));
  v11 = -[NSMutableData mutableBytes](objc_retainAutorelease(v10), "mutableBytes");
  objc_release(v10);
  memcpy(v11, &initialVector, v7);
  -[DLWKcpBlockCrypt encryptBlock:length:](self, "encryptBlock:length:", v11, v7);
  v12 = (char *)&v17 - ((a4 + 15) & 0xFFFFFFFFFFFFFFF0LL);
  if ( v7 <= a4 )
  {
    v14 = 0;
    v15 = 0;
    do
    {
      sub_1003F22C4(&v12[v15], (char *)a3 + v15, a4 - v15, v11, v7);
      memcpy(v11, &v12[v15], v7);
      -[DLWKcpBlockCrypt encryptBlock:length:](self, "encryptBlock:length:", v11, v7);
      v15 += v7;
      ++v14;
    }
    while ( a4 / v7 > v14 );
    v13 = v15;
  }
  else
  {
    v13 = 0;
  }
  sub_1003F22C4(&v12[v13], (char *)a3 + v13, a4 - v13, v11, v7);
  memcpy(a3, (char *)&v17 - ((a4 + 15) & 0xFFFFFFFFFFFFFFF0LL), a4);
  return a4;
}
