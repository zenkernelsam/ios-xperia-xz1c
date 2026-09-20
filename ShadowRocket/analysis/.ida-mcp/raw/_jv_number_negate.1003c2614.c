// _jv_number_negate @ 0x1003c2614
__int64 __fastcall jv_number_negate(unsigned __int8 a1, __int64 a2)
{
  __int64 v3; // x20
  __int64 v4; // x0

  if ( (a1 & 0xF) != 4 )
    sub_100523754();
  if ( (a1 & 0xF4) == 0x94 )
  {
    if ( a1 != 148 )
      sub_1005236E4();
    v3 = jv_mem_alloc((((2863311531u * (unsigned __int64)(unsigned int)(*(_DWORD *)(a2 + 24) + 2)) >> 32) & 0xFFFFFFFE) + 40);
    *(_DWORD *)v3 = 1;
    *(_QWORD *)(v3 + 8) = 0x7FF8000000000000LL;
    *(_QWORD *)(v3 + 16) = 0;
    v4 = sub_1003C2578();
    decNumberMinus(v3 + 24, a2 + 24, v4);
    return 148;
  }
  else
  {
    jv_number_value(a1, a2);
    return 4;
  }
}
