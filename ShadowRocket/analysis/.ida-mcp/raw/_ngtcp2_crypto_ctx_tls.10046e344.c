// _ngtcp2_crypto_ctx_tls @ 0x10046e344
__int64 __fastcall ngtcp2_crypto_ctx_tls(__int64 a1, __int64 a2)
{
  int v3; // w0
  int v4; // w20
  __int64 v5; // x0
  void *v6; // x8
  __int128 v7; // q0

  if ( sub_10035EF74(a2, a2) )
  {
    v3 = sub_1003084C8();
    if ( (unsigned int)(v3 - 50336516) >= 0xFFFFFFFD )
    {
      v4 = v3;
      if ( v3 == 50336515 )
      {
        v5 = sub_1002AC688();
      }
      else
      {
        if ( v3 == 50336514 )
        {
          *(_QWORD *)a1 = -[DLWKcpAes256GcmBlockCrypt aeadAlgorithm]_0();
          *(_QWORD *)(a1 + 8) = sub_100265370();
          *(_QWORD *)(a1 + 16) = sub_1002687E8();
          goto LABEL_11;
        }
        v5 = -[DLWKcpAes128GcmBlockCrypt aeadAlgorithm]_0();
      }
      *(_QWORD *)a1 = v5;
      *(_QWORD *)(a1 + 8) = sub_100265370();
      *(_QWORD *)(a1 + 16) = sub_100268794();
      if ( v4 == 50336513 )
      {
        v6 = &unk_100804780;
        goto LABEL_13;
      }
      if ( v4 != 50336514 )
      {
        v7 = xmmword_10066F970;
        v6 = &unk_100800FB4;
        goto LABEL_15;
      }
LABEL_11:
      v6 = &unk_100800FB0;
LABEL_13:
      v7 = xmmword_10066F980;
LABEL_15:
      *(_QWORD *)(a1 + 24) = v6;
      *(_OWORD *)(a1 + 32) = v7;
      return a1;
    }
  }
  return 0;
}
