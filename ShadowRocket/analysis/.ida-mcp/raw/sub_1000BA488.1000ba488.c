// sub_1000BA488 @ 0x1000ba488
void __fastcall sub_1000BA488(__int64 a1)
{
  void *v2; // x19
  void *v3; // x20
  DLWLogger *v4; // x21

  v2 = objc_autoreleasePoolPush();
  if ( (unsigned int)objc_msgSend(*(id *)(a1 + 32), "running") )
  {
    v3 = objc_msgSend(*(id *)(a1 + 40), "cf_pbuf_custom_ref");
    if ( (*(unsigned int (__fastcall **)(void *, __int64))(*(_QWORD *)(a1 + 32) + 184LL))(
           v3,
           *(_QWORD *)(a1 + 32) + 24LL) )
    {
      if ( byte_100804E10 == 1 )
      {
        v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v4, "log:format:", 0, CFSTR("tcp tunnel device read: input failed"));
        objc_release(v4);
      }
      pbuf_free(v3);
    }
  }
  objc_autoreleasePoolPop(v2);
}
