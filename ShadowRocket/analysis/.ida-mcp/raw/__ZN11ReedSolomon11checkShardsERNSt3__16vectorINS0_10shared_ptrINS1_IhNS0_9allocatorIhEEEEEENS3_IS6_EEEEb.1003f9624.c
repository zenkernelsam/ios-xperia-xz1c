// __ZN11ReedSolomon11checkShardsERNSt3__16vectorINS0_10shared_ptrINS1_IhNS0_9allocatorIhEEEEEENS3_IS6_EEEEb @ 0x1003f9624
void __fastcall ReedSolomon::checkShards(__int64 a1, __int64 *a2, char a3)
{
  __int64 v3; // x8
  __int64 v4; // x9
  unsigned __int64 v5; // x9
  __int64 v6; // x10
  unsigned __int64 v7; // x11
  void *exception; // x19
  __int64 v9; // x10

  v3 = *a2;
  v4 = a2[1] - *a2;
  if ( !v4 )
    goto LABEL_7;
  v5 = v4 >> 4;
  if ( v5 <= 1 )
    v5 = 1;
  v6 = *a2;
  v7 = v5;
  while ( !*(_QWORD *)v6 )
  {
    v6 += 16;
    if ( !--v7 )
      goto LABEL_7;
  }
  v9 = *(_QWORD *)(*(_QWORD *)v6 + 8LL) - **(_QWORD **)v6;
  if ( !(_DWORD)v9 )
  {
LABEL_7:
    exception = __cxa_allocate_exception(0x10u);
    sub_1003F4998(exception, "no shard data");
    goto LABEL_16;
  }
  do
  {
    if ( !*(_QWORD *)v3 )
    {
      if ( (a3 & 1) != 0 )
        goto LABEL_13;
LABEL_15:
      exception = __cxa_allocate_exception(0x10u);
      sub_1003F4998(exception, "shard sizes does not match");
LABEL_16:
      __cxa_throw(
        exception,
        (struct type_info *)&`typeinfo for'std::invalid_argument,
        (void (__fastcall *)(void *))&std::invalid_argument::~invalid_argument);
    }
    if ( *(_QWORD *)(*(_QWORD *)v3 + 8LL) - **(_QWORD **)v3 != (int)v9 )
      goto LABEL_15;
LABEL_13:
    v3 += 16;
    --v5;
  }
  while ( v5 );
}
