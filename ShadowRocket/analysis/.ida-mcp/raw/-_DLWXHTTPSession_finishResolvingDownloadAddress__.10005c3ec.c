// -[DLWXHTTPSession finishResolvingDownloadAddress:] @ 0x10005c3ec size=0xb4
void __cdecl -[DLWXHTTPSession finishResolvingDownloadAddress:](DLWXHTTPSession *self, SEL a2, bool a3)
{
  NSMutableIndexSet *v5; // x21
  void *v6; // x22
  NSMutableIndexSet *v7; // x21
  _QWORD v8[5]; // [xsp+0h] [xbp-50h] BYREF
  bool v9; // [xsp+28h] [xbp-28h]

  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession downloadStreamIds](self, "downloadStreamIds"));
  v6 = -[NSMutableIndexSet copy](v5, "copy");
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession downloadStreamIds](self, "downloadStreamIds"));
  -[NSMutableIndexSet removeAllIndexes](v7, "removeAllIndexes");
  objc_release(v7);
  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_10005C4A0;
  v8[3] = &unk_100719C18;
  v9 = a3;
  v8[4] = self;
  objc_msgSend(v6, "enumerateIndexesUsingBlock:", v8);
  objc_release(v6);
}