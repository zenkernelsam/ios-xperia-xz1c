// _tailscale_client_new @ 0x1003a3b1c
char *__fastcall tailscale_client_new(__int64 a1, __int64 a2, __int64 a3)
{
  char *v3; // x19
  char *v7; // x0
  _BYTE *v8; // x21
  __int128 v9; // q1
  __int128 v10; // q1
  __int128 v11; // q1
  __int128 v12; // q1
  __int128 v13; // q0
  __int128 v14; // q1
  __int128 v15; // q3
  const char *v16; // x1
  const char *v17; // x1
  const char *v18; // x1
  __int128 v19; // q1
  __int64 v20; // x9
  _OWORD *v21; // x8
  __int128 v22; // q1
  size_t v23; // x24
  char *v24; // x0
  char *v25; // x23
  char *v26; // x0
  size_t v27; // x21
  char *v28; // x0
  _OWORD *v29; // x0
  char *v30; // x1
  __int128 v32; // [xsp+8h] [xbp-A8h] BYREF
  __int64 (__fastcall *v33)(); // [xsp+18h] [xbp-98h]
  __int64 (__fastcall *v34)(); // [xsp+20h] [xbp-90h]
  __int64 (__fastcall *v35)(); // [xsp+28h] [xbp-88h]
  __int128 v36; // [xsp+30h] [xbp-80h] BYREF
  __int64 (__fastcall *v37)(); // [xsp+40h] [xbp-70h]
  __int64 (__fastcall *v38)(); // [xsp+48h] [xbp-68h]
  __int64 (__fastcall *v39)(); // [xsp+50h] [xbp-60h]
  __int64 (__fastcall *v40)(int, int, int, void *, size_t); // [xsp+58h] [xbp-58h]
  __int64 (__fastcall *v41)(); // [xsp+60h] [xbp-50h]
  uint64_t (*v42)(); // [xsp+68h] [xbp-48h]
  __int64 (__fastcall *v43)(); // [xsp+70h] [xbp-40h]
  __int64 (__fastcall *v44)(); // [xsp+78h] [xbp-38h]

  v3 = 0;
  if ( !a1 || !a2 )
    return v3;
  if ( !*(_QWORD *)a2 || !*(_QWORD *)(a2 + 16) || !*(_QWORD *)(a2 + 24) || !*(_QWORD *)(a2 + 32) )
    return 0;
  v7 = (char *)calloc(1u, 0x84CA8u);
  v3 = v7;
  if ( !v7 )
    return v3;
  *((_QWORD *)v7 + 67904) = a3;
  v8 = v7 + 535628;
  v9 = *(_OWORD *)(a2 + 48);
  *((_OWORD *)v7 + 33948) = *(_OWORD *)(a2 + 32);
  *((_OWORD *)v7 + 33949) = v9;
  v10 = *(_OWORD *)(a2 + 80);
  *((_OWORD *)v7 + 33950) = *(_OWORD *)(a2 + 64);
  *((_OWORD *)v7 + 33951) = v10;
  v11 = *(_OWORD *)(a2 + 16);
  *((_OWORD *)v7 + 33946) = *(_OWORD *)a2;
  *((_OWORD *)v7 + 33947) = v11;
  v12 = *(_OWORD *)(a1 + 16);
  *(_OWORD *)(v7 + 543240) = *(_OWORD *)a1;
  *(_OWORD *)(v7 + 543256) = v12;
  v13 = *(_OWORD *)(a1 + 32);
  v14 = *(_OWORD *)(a1 + 48);
  v15 = *(_OWORD *)(a1 + 80);
  *(_OWORD *)(v7 + 543304) = *(_OWORD *)(a1 + 64);
  *(_OWORD *)(v7 + 543320) = v15;
  *(_OWORD *)(v7 + 543272) = v13;
  *(_OWORD *)(v7 + 543288) = v14;
  *((_DWORD *)v7 + 133923) = -1;
  *((_DWORD *)v7 + 135782) = 1;
  *((_QWORD *)v7 + 67857) = wireguard_sys_now_ns();
  v3[542867] = 1;
  *((_WORD *)v3 + 271435) = *(_WORD *)(a1 + 89);
  v16 = *(const char **)(a1 + 64);
  if ( !v16 )
    v16 = "https://controlplane.tailscale.com";
  *((_QWORD *)v3 + 67913) = strncpy(v3 + 543336, v16, 0xFFu);
  v17 = *(const char **)(a1 + 72);
  if ( v17 )
    *((_QWORD *)v3 + 67914) = strncpy(v3 + 543592, v17, 0xFFu);
  v18 = *(const char **)(a1 + 80);
  if ( v18 )
    *((_QWORD *)v3 + 67915) = strncpy(v3 + 543848, v18, 0x3Fu);
  v19 = *(_OWORD *)(a1 + 16);
  *(_OWORD *)(v3 + 535564) = *(_OWORD *)a1;
  *(_OWORD *)(v3 + 535580) = v19;
  sub_1002B8824(v3 + 535596, a1, &unk_10060B480);
  v20 = 0;
  v21 = (_OWORD *)(a1 + 32);
  while ( !*((_BYTE *)v21 + v20) )
  {
    if ( ++v20 == 32 )
    {
      sub_1002E7330(v3 + 535628, 32);
      goto LABEL_19;
    }
  }
  v22 = *(_OWORD *)(a1 + 48);
  *(_OWORD *)(v3 + 535628) = *v21;
  *(_OWORD *)(v3 + 535644) = v22;
LABEL_19:
  *v8 &= 0xF8u;
  v3[535659] = v3[535659] & 0x3F | 0x40;
  sub_1002B8824(v3 + 535660, v3 + 535628, &unk_10060B480);
  *(_QWORD *)&v36 = v3;
  *((_QWORD *)&v36 + 1) = sub_1003A3E28;
  v37 = sub_1003A3ED4;
  v38 = sub_1003A3F04;
  v39 = sub_1003A3FB4;
  v40 = sub_1003A3FE4;
  v41 = sub_1003A4134;
  v42 = j__wireguard_sys_now_ns;
  v43 = sub_1003A4688;
  v44 = sub_1003A46A8;
  v23 = magicsock_size();
  v24 = (char *)malloc(v23);
  if ( !v24 )
    goto LABEL_27;
  v25 = v24;
  v26 = magicsock_init(v24, v23, v3 + 535564, v3 + 535628, &v36);
  *(_QWORD *)v3 = v26;
  if ( !v26 )
  {
LABEL_26:
    free(v25);
    goto LABEL_27;
  }
  *(_QWORD *)&v32 = v3;
  *((_QWORD *)&v32 + 1) = sub_1003A46C8;
  v33 = sub_1003A471C;
  v34 = sub_1003A4830;
  v35 = sub_1003A48CC;
  v27 = control_client_size();
  v28 = (char *)malloc(v27);
  if ( !v28 )
  {
LABEL_27:
    tailscale_client_free(v3);
    return 0;
  }
  v25 = v28;
  v29 = control_client_init(v28, v27, &v32);
  *((_QWORD *)v3 + 1) = v29;
  if ( !v29 )
    goto LABEL_26;
  v30 = *(char **)(a1 + 72);
  if ( v30 )
    control_set_auth_key((__int64)v29, v30);
  sub_1003A48D8(v3, 2, "tailscale_client_new: initialised");
  return v3;
}
