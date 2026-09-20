// _llhttp__on_chunk_extension_name_complete @ 0x100419590
__int64 __fastcall llhttp__on_chunk_extension_name_complete(__int64 a1)
{
  __int64 v1; // x8
  __int64 (*v2)(void); // x1

  v1 = *(_QWORD *)(a1 + 88);
  if ( v1 && (v2 = *(__int64 (**)(void))(v1 + 160)) != 0 )
    return v2();
  else
    return 0;
}
