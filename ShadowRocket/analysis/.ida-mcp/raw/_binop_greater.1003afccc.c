// _binop_greater @ 0x1003afccc
__int64 binop_greater()
{
  _BOOL8 v0; // x0

  v0 = (int)jv_cmp() > 0;
  return jv_bool(v0);
}
