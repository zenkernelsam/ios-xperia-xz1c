// _jv_invalid_has_msg @ 0x1003c2178
bool __fastcall jv_invalid_has_msg(unsigned __int8 a1, _QWORD *a2)
{
  _BOOL8 v2; // x19

  if ( (a1 & 0xF) != 0 )
    sub_1005235F8();
  v2 = (a1 & 0xF0) == 128;
  jv_free(a1, a2);
  return v2;
}
