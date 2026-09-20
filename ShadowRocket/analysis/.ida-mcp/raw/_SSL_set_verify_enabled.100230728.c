// _SSL_set_verify_enabled @ 0x100230728
__int64 __fastcall SSL_set_verify_enabled(__int64 a1, int a2)
{
  if ( a2 )
    return sub_1003690F0(a1, 1, 0);
  else
    return sub_10035E19C(a1, 1, sub_100230748);
}
