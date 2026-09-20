// _ngtcp2_conn_client_new_versioned @ 0x100472c18
__int64 __fastcall ngtcp2_conn_client_new_versioned(
        _QWORD *a1,
        _OWORD *a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6)
{
  __int64 v8; // x21
  __int64 v9; // x8
  __int128 v10; // q1
  __int64 v11; // x0

  v8 = sub_100472CC0(a1, a2, a3, a4, a5, a6);
  if ( !(_DWORD)v8 )
  {
    v9 = *a1;
    v10 = a2[1];
    *(_OWORD *)(v9 + 576) = *a2;
    *(_OWORD *)(v9 + 592) = v10;
    v11 = *a1;
    *(_DWORD *)(v11 + 192) = 0;
    *(_QWORD *)(v11 + 7288) = 0;
    *(_QWORD *)(v11 + 7304) = 2;
    *(_DWORD *)(v11 + 9984) |= 0x40000u;
    v8 = ngtcp2_conn_commit_local_transport_params();
    if ( (_DWORD)v8 )
    {
      ngtcp2_conn_del(*a1);
      *a1 = 0;
    }
  }
  return v8;
}
