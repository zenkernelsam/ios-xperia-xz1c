// -[DLWMieruCipher increaseNonceBytes:length:] @ 0x1000c65fc
void __cdecl -[DLWMieruCipher increaseNonceBytes:length:](DLWMieruCipher *self, SEL a2, char *a3, unsigned __int64 a4)
{
  unsigned __int64 v4; // x8
  __int16 v5; // w9

  v4 = a4 - 1;
  do
  {
    if ( (v4 & 0x8000000000000000LL) != 0 )
      break;
    v5 = (unsigned __int8)a3[v4--]++ + 1;
  }
  while ( (v5 & 0x100) != 0 );
}
