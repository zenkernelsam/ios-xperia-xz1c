// _obfs_fillcrc32 @ 0x1004a0464
char *__fastcall obfs_fillcrc32(char *result, int a2)
{
  __int64 v2; // x8
  unsigned int v3; // w9
  __int64 v4; // x10
  char *v5; // x11
  char v6; // t1

  v2 = (unsigned int)(a2 - 4);
  if ( a2 == 4 )
  {
    v2 = 0;
    v3 = -1;
  }
  else
  {
    v3 = -1;
    v4 = (unsigned int)(a2 - 4);
    v5 = result;
    do
    {
      v6 = *v5++;
      v3 = dword_1008048B0[(unsigned __int8)(v6 ^ v3)] ^ (v3 >> 8);
      --v4;
    }
    while ( v4 );
  }
  *(_DWORD *)&result[v2] = v3;
  return result;
}
