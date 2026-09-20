// _gen_op_targetlater @ 0x1003b850c
double __fastcall gen_op_targetlater(unsigned int a1)
{
  __int64 v2; // x0

  if ( (opcode_describe(a1)[16] & 8) == 0 )
    sub_1005226A8();
  v2 = jv_mem_alloc(160);
  *(_QWORD *)v2 = 0;
  *(_QWORD *)(v2 + 8) = 0;
  *(_DWORD *)(v2 + 16) = a1;
  *(_DWORD *)(v2 + 152) = -1;
  *(_QWORD *)(v2 + 88) = 0;
  *(_QWORD *)(v2 + 96) = 0;
  *(_QWORD *)(v2 + 104) = -1;
  *(_OWORD *)(v2 + 112) = 0u;
  *(_OWORD *)(v2 + 128) = 0u;
  *(_QWORD *)(v2 + 72) = -1;
  *(_QWORD *)(v2 + 80) = 0;
  *(_QWORD *)(v2 + 64) = 0;
  *(_QWORD *)(v2 + 32) = 0;
  return 0.0;
}
