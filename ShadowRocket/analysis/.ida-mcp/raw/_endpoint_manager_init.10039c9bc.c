// _endpoint_manager_init @ 0x10039c9bc
char *__fastcall endpoint_manager_init(char *a1, unsigned __int64 a2)
{
  char *result; // x0
  __int64 v4; // x8
  __int64 v5; // x9

  result = 0;
  if ( a1 && a2 >= 0x40608 )
  {
    bzero(a1, 0x40608u);
    v4 = 3948;
    v5 = 64;
    do
    {
      *(_DWORD *)&a1[v4] = -1;
      v4 += 4120;
      --v5;
    }
    while ( v5 );
    return a1;
  }
  return result;
}
