// _gen_op_target @ 0x1003b8494
double __fastcall gen_op_target(unsigned int a1, __int64 a2, __int64 a3)
{
  __int64 v5; // x0

  if ( (opcode_describe(a1)[16] & 8) == 0 )
    sub_100522680();
  if ( !a3 )
    sub_100522658();
  v5 = jv_mem_alloc(160);
  *(_QWORD *)v5 = 0;
  *(_QWORD *)(v5 + 8) = 0;
  *(_DWORD *)(v5 + 16) = a1;
  *(_DWORD *)(v5 + 152) = -1;
  *(_QWORD *)(v5 + 88) = 0;
  *(_QWORD *)(v5 + 96) = 0;
  *(_QWORD *)(v5 + 104) = -1;
  *(_OWORD *)(v5 + 112) = 0u;
  *(_OWORD *)(v5 + 128) = 0u;
  *(_QWORD *)(v5 + 72) = -1;
  *(_QWORD *)(v5 + 80) = 0;
  *(_QWORD *)(v5 + 64) = 0;
  *(_QWORD *)(v5 + 32) = a3;
  return 0.0;
}
