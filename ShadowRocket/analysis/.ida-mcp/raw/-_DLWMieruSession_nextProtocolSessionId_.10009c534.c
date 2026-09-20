// -[DLWMieruSession nextProtocolSessionId] @ 0x10009c534 size=0x24
unsigned int __cdecl -[DLWMieruSession nextProtocolSessionId](DLWMieruSession *self, SEL a2)
{
  unsigned __int64 v2; // x0
  bool v3; // zf

  do
  {
    v2 = __ldxr((unsigned __int64 *)&qword_100801510);
    if ( __stxr(v2 + 1, (unsigned __int64 *)&qword_100801510) )
      v3 = 1;
    else
      v3 = (_DWORD)v2 == 0;
  }
  while ( v3 );
  return v2;
}