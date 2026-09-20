// -[DLWSnappyStreamWriter writeBytes:length:] @ 0x1003f3d04
void __cdecl -[DLWSnappyStreamWriter writeBytes:length:](
        DLWSnappyStreamWriter *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  void (__fastcall **v7)(id, void *, __int64); // x22
  int v8; // w22
  unsigned __int64 v9; // x23
  void (__fastcall **v10)(id, _QWORD *, __int64); // x22
  id v11; // x0
  void *v12; // x22
  __int64 v13; // [xsp+0h] [xbp-40h] BYREF

  if ( !-[DLWSnappyStreamWriter wroteStreamHeader](self, "wroteStreamHeader") )
  {
    -[DLWSnappyStreamWriter setWroteStreamHeader:](self, "setWroteStreamHeader:", 1);
    v7 = (void (__fastcall **)(id, void *, __int64))objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamWriter block](self, "block"));
    v7[2](v7, &unk_100659B80, 10);
    objc_release(v7);
  }
  v8 = snappy_crc32_sum(a3, a4);
  v9 = -[DLWSnappyStreamWriter compressBytes:length:](self, "compressBytes:length:", a3, a4);
  LOBYTE(v13) = v9 == a4;
  *(_WORD *)((char *)&v13 + 1) = v9 + 4;
  BYTE3(v13) = (unsigned int)(v9 + 4) >> 16;
  HIDWORD(v13) = v8;
  v10 = (void (__fastcall **)(id, _QWORD *, __int64))objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamWriter block](self, "block", v13));
  v10[2](v10, &v13, 8);
  objc_release(v10);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamWriter block](self, "block"));
  v12 = v11;
  if ( v9 == a4 )
    (*((void (__fastcall **)(id, const char *, unsigned __int64))v11 + 2))(v11, a3, a4);
  else
    (*((void (__fastcall **)(id, unsigned __int8 *, unsigned __int64))v11 + 2))(v11, self->compressed, v9);
  objc_release(v12);
}
