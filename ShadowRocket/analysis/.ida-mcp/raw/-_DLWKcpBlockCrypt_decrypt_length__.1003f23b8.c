// -[DLWKcpBlockCrypt decrypt:length:] @ 0x1003f23b8
unsigned __int64 __cdecl -[DLWKcpBlockCrypt decrypt:length:](
        DLWKcpBlockCrypt *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  size_t v7; // x21
  NSMutableData *v8; // x23
  NSMutableData *v9; // x23
  NSMutableData *v10; // x25
  _OWORD *v11; // x23
  NSMutableData *v12; // x25
  char *v13; // x26
  char *v14; // x20
  __int64 v15; // x8
  unsigned __int64 v16; // x20
  int v17; // w28
  void *v18; // x25
  char *v19; // x27
  char *v20; // x1
  __int64 v22; // [xsp+0h] [xbp-70h] BYREF
  unsigned __int64 v23; // [xsp+8h] [xbp-68h]
  char *v24; // [xsp+10h] [xbp-60h]

  v7 = -[DLWKcpBlockCrypt blockSize](self, "blockSize");
  v8 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt decryptBuffer](self, "decryptBuffer"));
  objc_release(v8);
  if ( !v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 2 * v7));
    -[DLWKcpBlockCrypt setDecryptBuffer:](self, "setDecryptBuffer:", v9);
    objc_release(v9);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt decryptBuffer](self, "decryptBuffer"));
  v11 = -[NSMutableData mutableBytes](objc_retainAutorelease(v10), "mutableBytes");
  objc_release(v10);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt decryptBuffer](self, "decryptBuffer"));
  v13 = -[NSMutableData mutableBytes](objc_retainAutorelease(v12), "mutableBytes");
  objc_release(v12);
  v14 = (char *)&v22 - ((a4 + 15) & 0xFFFFFFFFFFFFFFF0LL);
  *v11 = initialVector;
  -[DLWKcpBlockCrypt encryptBlock:length:](self, "encryptBlock:length:", v11, v7);
  if ( v7 <= a4 )
  {
    v24 = (char *)&v22 - ((a4 + 15) & 0xFFFFFFFFFFFFFFF0LL);
    v16 = 0;
    v17 = 0;
    v23 = a4 / v7;
    do
    {
      v18 = a3;
      v19 = (char *)a3 + v17;
      memcpy(&v13[v7], v19, v7);
      -[DLWKcpBlockCrypt encryptBlock:length:](self, "encryptBlock:length:", &v13[v7], v7);
      v20 = v19;
      a3 = v18;
      sub_1003F22C4(&v24[v17], v20, a4 - v17, v11, v7);
      memcpy((char *)&v22 - ((v7 + 15) & 0xFFFFFFFFFFFFFFF0LL), &v13[v7], v7);
      memcpy(&v13[v7], v11, v7);
      memcpy(v11, (char *)&v22 - ((v7 + 15) & 0xFFFFFFFFFFFFFFF0LL), v7);
      v17 += (unsigned int)-[DLWKcpBlockCrypt blockSize](self, "blockSize");
      ++v16;
    }
    while ( v23 > v16 );
    v15 = v17;
    v14 = v24;
  }
  else
  {
    v15 = 0;
  }
  sub_1003F22C4(&v14[v15], (char *)a3 + v15, a4 - v15, v11, v7);
  memcpy(a3, v14, a4);
  return a4;
}
