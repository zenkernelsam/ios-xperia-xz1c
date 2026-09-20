// __ZN11ReedSolomon14codeSomeShardsERNSt3__16vectorINS0_10shared_ptrINS1_IhNS0_9allocatorIhEEEEEENS3_IS6_EEEES9_S9_i @ 0x1003f9730
void __fastcall ReedSolomon::codeSomeShards(int *a1, _QWORD *a2, _QWORD *a3, _QWORD *a4, int a5)
{
  __int64 v10; // x25
  __int64 v11; // x26
  __int128 v12; // q0
  std::__shared_weak_count *v13; // x24
  unsigned __int64 *v14; // x8
  unsigned __int64 v15; // x9
  __int64 v16; // x27
  unsigned __int8 *v17; // x8
  __int64 v18; // x0
  unsigned __int64 *v19; // x8
  unsigned __int64 v20; // x9
  __int128 v21; // q0
  unsigned __int64 *v22; // x8
  unsigned __int64 v23; // x9
  std::__shared_weak_count *v24; // x24
  unsigned __int64 *v25; // x8
  unsigned __int64 v26; // x9
  std::__shared_weak_count *v27; // x24
  unsigned __int64 *v28; // x9
  unsigned __int64 v29; // x8
  __int64 v30; // x0
  unsigned __int64 *v31; // x8
  unsigned __int64 v32; // x9
  __int128 v33; // q0
  unsigned __int64 *v34; // x8
  unsigned __int64 v35; // x9
  std::__shared_weak_count *v36; // x24
  unsigned __int64 *v37; // x8
  unsigned __int64 v38; // x9
  unsigned __int64 *v39; // x9
  unsigned __int64 *p_shared_owners; // x8
  unsigned __int64 v41; // x9
  __int128 v42; // [xsp+0h] [xbp-A0h] BYREF
  __int128 v43; // [xsp+10h] [xbp-90h] BYREF
  __int128 v44; // [xsp+20h] [xbp-80h] BYREF
  __int128 v45; // [xsp+30h] [xbp-70h] BYREF
  __int128 v46; // [xsp+40h] [xbp-60h]

  if ( *a1 >= 1 )
  {
    v10 = 0;
    v11 = (unsigned int)a5;
    while ( 1 )
    {
      v12 = *(_OWORD *)(*a3 + 16 * v10);
      v46 = v12;
      v13 = (std::__shared_weak_count *)*((_QWORD *)&v12 + 1);
      if ( *((_QWORD *)&v12 + 1) )
      {
        v14 = (unsigned __int64 *)(*((_QWORD *)&v12 + 1) + 8LL);
        do
          v15 = __ldxr(v14);
        while ( __stxr(v15 + 1, v14) );
      }
      if ( a5 >= 1 )
        break;
LABEL_42:
      if ( v13 )
      {
        p_shared_owners = (unsigned __int64 *)&v13->__shared_owners_;
        do
          v41 = __ldaxr(p_shared_owners);
        while ( __stlxr(v41 - 1, p_shared_owners) );
        if ( !v41 )
        {
          ((void (__fastcall *)(std::__shared_weak_count *))v13->__on_zero_shared)(v13);
          std::__shared_weak_count::__release_weak(v13);
        }
      }
      if ( ++v10 >= *a1 )
        return;
    }
    v16 = 0;
    while ( 1 )
    {
      v17 = **(unsigned __int8 ***)(*a2 + 16 * v16);
      if ( v10 )
      {
        v18 = v17[v10];
        v43 = v46;
        if ( *((_QWORD *)&v46 + 1) )
        {
          v19 = (unsigned __int64 *)(*((_QWORD *)&v46 + 1) + 8LL);
          do
            v20 = __ldxr(v19);
          while ( __stxr(v20 + 1, v19) );
        }
        v21 = *(_OWORD *)(*a4 + 16 * v16);
        v42 = v21;
        if ( *((_QWORD *)&v21 + 1) )
        {
          v22 = (unsigned __int64 *)(*((_QWORD *)&v21 + 1) + 8LL);
          do
            v23 = __ldxr(v22);
          while ( __stxr(v23 + 1, v22) );
        }
        galMulSliceXor(v18, (__int64 **)&v43, (__int64 **)&v42);
        v24 = (std::__shared_weak_count *)*((_QWORD *)&v42 + 1);
        if ( *((_QWORD *)&v42 + 1) )
        {
          v25 = (unsigned __int64 *)(*((_QWORD *)&v42 + 1) + 8LL);
          do
            v26 = __ldaxr(v25);
          while ( __stlxr(v26 - 1, v25) );
          if ( !v26 )
          {
            ((void (__fastcall *)(std::__shared_weak_count *))v24->__on_zero_shared)(v24);
            std::__shared_weak_count::__release_weak(v24);
          }
        }
        v27 = (std::__shared_weak_count *)*((_QWORD *)&v43 + 1);
        if ( !*((_QWORD *)&v43 + 1) )
          goto LABEL_40;
        v28 = (unsigned __int64 *)(*((_QWORD *)&v43 + 1) + 8LL);
        do
          v29 = __ldaxr(v28);
        while ( __stlxr(v29 - 1, v28) );
      }
      else
      {
        v30 = *v17;
        v45 = v46;
        if ( *((_QWORD *)&v46 + 1) )
        {
          v31 = (unsigned __int64 *)(*((_QWORD *)&v46 + 1) + 8LL);
          do
            v32 = __ldxr(v31);
          while ( __stxr(v32 + 1, v31) );
        }
        v33 = *(_OWORD *)(*a4 + 16 * v16);
        v44 = v33;
        if ( *((_QWORD *)&v33 + 1) )
        {
          v34 = (unsigned __int64 *)(*((_QWORD *)&v33 + 1) + 8LL);
          do
            v35 = __ldxr(v34);
          while ( __stxr(v35 + 1, v34) );
        }
        galMulSlice(v30, (__int64 **)&v45, (__int64 **)&v44);
        v36 = (std::__shared_weak_count *)*((_QWORD *)&v44 + 1);
        if ( *((_QWORD *)&v44 + 1) )
        {
          v37 = (unsigned __int64 *)(*((_QWORD *)&v44 + 1) + 8LL);
          do
            v38 = __ldaxr(v37);
          while ( __stlxr(v38 - 1, v37) );
          if ( !v38 )
          {
            ((void (__fastcall *)(std::__shared_weak_count *))v36->__on_zero_shared)(v36);
            std::__shared_weak_count::__release_weak(v36);
          }
        }
        v27 = (std::__shared_weak_count *)*((_QWORD *)&v45 + 1);
        if ( !*((_QWORD *)&v45 + 1) )
          goto LABEL_40;
        v39 = (unsigned __int64 *)(*((_QWORD *)&v45 + 1) + 8LL);
        do
          v29 = __ldaxr(v39);
        while ( __stlxr(v29 - 1, v39) );
      }
      if ( !v29 )
      {
        ((void (__fastcall *)(std::__shared_weak_count *))v27->__on_zero_shared)(v27);
        std::__shared_weak_count::__release_weak(v27);
      }
LABEL_40:
      if ( ++v16 == v11 )
      {
        v13 = (std::__shared_weak_count *)*((_QWORD *)&v46 + 1);
        goto LABEL_42;
      }
    }
  }
}
