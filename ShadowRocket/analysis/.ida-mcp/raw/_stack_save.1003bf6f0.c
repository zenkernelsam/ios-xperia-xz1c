// _stack_save @ 0x1003bf6f0
__int64 __fastcall stack_save(int32x2_t *a1, __int64 a2, __int64 a3)
{
  __int32 v6; // w0
  int32x2_t *v7; // x22
  __int64 v8; // x0
  __int32 v9; // w0
  __int64 result; // x0
  int32x2_t v11; // x1

  v6 = sub_1003BF4F8(&a1[7], a1[10].u32[0], 40);
  a1[10].i32[0] = v6;
  v7 = (int32x2_t *)(*(_QWORD *)&a1[7] + v6);
  *v7 = vrev64_s32(a1[9]);
  if ( (unsigned int)jv_get_kind(*(_QWORD *)&a1[11], *(_QWORD *)&a1[12]) == 6 )
  {
    v8 = jv_copy(*(_QWORD *)&a1[11], *(_QWORD *)&a1[12]);
    v9 = jv_array_length(v8);
  }
  else
  {
    v9 = 0;
  }
  v7[1].i32[0] = v9;
  result = jv_copy(*(_QWORD *)&a1[13], *(_QWORD *)&a1[14]);
  v7[2] = (int32x2_t)result;
  v7[3] = v11;
  v7[1].i32[1] = a1[15].i32[0];
  v7[4] = (int32x2_t)a2;
  a1[9].i32[0] = HIDWORD(a3);
  a1[9].i32[1] = a3;
  return result;
}
