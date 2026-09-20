// _binop_notequal @ 0x1003afc50
__int64 __fastcall binop_notequal(__int64 a1)
{
  _BOOL8 v1; // x0

  v1 = (unsigned int)jv_equal(a1) == 0;
  return jv_bool(v1);
}
