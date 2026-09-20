// +[GCDAsyncSocket bindSocket:family:toInterface:] @ 0x10021481c size=0x94
int __cdecl +[GCDAsyncSocket bindSocket:family:toInterface:](id a1, SEL a2, int a3, int a4, unsigned int a5)
{
  int v6; // w1
  int v7; // w2
  __int64 v9; // [xsp+0h] [xbp-20h] BYREF
  unsigned int v10; // [xsp+Ch] [xbp-14h] BYREF

  v10 = a5;
  if ( a5
    && (a4 != 30 ? (v6 = 0) : (v6 = 41),
        a4 != 30 ? (v7 = 25) : (v7 = 125),
        setsockopt(a3, v6, v7, &v10, 4u) == -1 || (v9 = 1, setsockopt(a3, 0xFFFF, 128, &v9, 8u) == -1)) )
  {
    return *__error();
  }
  else
  {
    return 0;
  }
}