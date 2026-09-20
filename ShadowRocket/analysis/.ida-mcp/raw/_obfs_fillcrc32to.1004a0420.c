// _obfs_fillcrc32to @ 0x1004a0420
char *__fastcall obfs_fillcrc32to(char *result, unsigned int a2, int *a3)
{
  __int64 v3; // x8
  unsigned int v4; // w9
  char v5; // t1
  int v6; // w8

  if ( a2 )
  {
    v3 = a2;
    v4 = -1;
    do
    {
      v5 = *result++;
      v4 = dword_1008048B0[(unsigned __int8)(v5 ^ v4)] ^ (v4 >> 8);
      --v3;
    }
    while ( v3 );
    v6 = ~v4;
  }
  else
  {
    v6 = 0;
  }
  *a3 = v6;
  return result;
}
