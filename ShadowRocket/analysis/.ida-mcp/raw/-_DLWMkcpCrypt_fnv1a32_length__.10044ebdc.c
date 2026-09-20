// -[DLWMkcpCrypt fnv1a32:length:] @ 0x10044ebdc
unsigned int __cdecl -[DLWMkcpCrypt fnv1a32:length:](DLWMkcpCrypt *self, SEL a2, char *a3, unsigned __int64 a4)
{
  unsigned int result; // w0
  char *v5; // x8
  int v6; // t1

  result = -2128831035;
  if ( (__int64)a4 >= 1 )
  {
    v5 = &a3[a4];
    do
    {
      v6 = (unsigned __int8)*a3++;
      result = 16777619 * (result ^ v6);
    }
    while ( a3 < v5 );
  }
  return result;
}
