// _jv_number_value @ 0x1003c238c
double __fastcall jv_number_value(unsigned __int8 a1, __int64 a2)
{
  if ( (a1 & 0xF) != 4 )
    sub_100523694();
  if ( (a1 & 0xF4) != 0x94 )
    return *(double *)&a2;
  if ( a1 != 148 )
    sub_1005235D0();
  return *(double *)(a2 + 8);
}
