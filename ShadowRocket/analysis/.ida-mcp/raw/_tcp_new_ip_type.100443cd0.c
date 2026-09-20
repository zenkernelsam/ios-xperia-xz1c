// _tcp_new_ip_type @ 0x100443cd0
void __fastcall tcp_new_ip_type(char a1)
{
  __int64 v2; // x0

  tcp_alloc(64);
  if ( v2 )
  {
    *(_BYTE *)(v2 + 20) = a1;
    *(_BYTE *)(v2 + 44) = a1;
  }
}
