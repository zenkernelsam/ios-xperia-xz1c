// _jvp_number_is_nan @ 0x1003c2464
bool __fastcall jvp_number_is_nan(unsigned __int8 a1, __int64 a2)
{
  if ( (a1 & 0xF) != 4 )
    sub_1005236BC();
  if ( (a1 & 0xF4) != 0x94 )
    return 0;
  if ( a1 != 148 )
    sub_1005236E4();
  return (*(_BYTE *)(a2 + 32) & 0x30) != 0;
}
