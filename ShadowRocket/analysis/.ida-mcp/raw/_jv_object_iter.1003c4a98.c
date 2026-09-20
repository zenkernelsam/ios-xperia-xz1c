// _jv_object_iter @ 0x1003c4a98
__int64 __fastcall jv_object_iter(__int64 a1, __int64 a2)
{
  if ( (a1 & 0xF) != 7 )
    sub_100523E9C(a1, a2);
  return jv_object_iter_next(a1, a2, 0xFFFFFFFFLL);
}
