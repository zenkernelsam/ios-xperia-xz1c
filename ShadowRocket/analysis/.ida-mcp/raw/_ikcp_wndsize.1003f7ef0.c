// _ikcp_wndsize @ 0x1003f7ef0
__int64 __fastcall ikcp_wndsize(__int64 a1, int a2, int a3)
{
  int v3; // w8

  if ( a1 )
  {
    if ( a2 >= 1 )
      *(_DWORD *)(a1 + 56) = a2;
    if ( a3 >= 1 )
    {
      if ( (unsigned int)a3 <= 0x80 )
        v3 = 128;
      else
        v3 = a3;
      *(_DWORD *)(a1 + 60) = v3;
    }
  }
  return 0;
}
