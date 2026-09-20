// _jvp_dtoa_context_init @ 0x1003c833c
double __fastcall jvp_dtoa_context_init(__int64 a1)
{
  *(_QWORD *)(a1 + 64) = 0;
  *(_OWORD *)(a1 + 32) = 0u;
  *(_OWORD *)(a1 + 48) = 0u;
  *(_OWORD *)a1 = 0u;
  *(_OWORD *)(a1 + 16) = 0u;
  return 0.0;
}
