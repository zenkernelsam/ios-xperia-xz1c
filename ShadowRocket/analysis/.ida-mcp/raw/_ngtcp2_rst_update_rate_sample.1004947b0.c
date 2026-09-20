// _ngtcp2_rst_update_rate_sample @ 0x1004947b0
__int64 __fastcall ngtcp2_rst_update_rate_sample(__int64 result, __int64 a2, __int64 a3)
{
  *(_QWORD *)(result + 80) += *(_QWORD *)(a2 + 48);
  *(_QWORD *)(result + 88) = a3;
  if ( *(_QWORD *)(result + 24) == -1 || *(_QWORD *)(a2 + 96) > *(_QWORD *)(result + 64) )
  {
    *(_QWORD *)(result + 16) = *(_QWORD *)(a2 + 56);
    *(_QWORD *)(result + 24) = *(_QWORD *)(a2 + 64);
    *(_DWORD *)(result + 72) = *(_DWORD *)(a2 + 104);
    *(_QWORD *)(result + 48) = *(_QWORD *)(a2 + 32) - *(_QWORD *)(a2 + 72);
    *(_QWORD *)(result + 56) = a3 - *(_QWORD *)(a2 + 64);
    *(_QWORD *)(result + 64) = *(_QWORD *)(a2 + 96);
    *(_QWORD *)(result + 96) = *(_QWORD *)(a2 + 32);
  }
  return result;
}
