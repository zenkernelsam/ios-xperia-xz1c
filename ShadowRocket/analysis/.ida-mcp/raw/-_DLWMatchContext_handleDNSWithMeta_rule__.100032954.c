// -[DLWMatchContext handleDNSWithMeta:rule:] @ 0x100032954
void __cdecl -[DLWMatchContext handleDNSWithMeta:rule:](DLWMatchContext *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  const char *v8; // x1
  void *v9; // x8
  void *v10; // x24
  void *v11; // x21
  DLWDNSTunnel *v12; // x22
  void *v13; // x23
  _QWORD v14[4]; // [xsp+0h] [xbp-70h] BYREF
  id v15; // [xsp+20h] [xbp-50h] BYREF
  id location; // [xsp+28h] [xbp-48h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend_meta(v9, self, v8));
  objc_release(v10);
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "finalHost"));
  objc_initWeak(&location, self);
  v12 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "queue"));
  v14[0] = _NSConcreteStackBlock;
  v14[1] = 3254779904LL;
  v14[2] = sub_100032ACC;
  v14[3] = &unk_100719210;
  objc_copyWeak(&v15, &location);
  -[DLWDNSTunnel lookup:options:queue:block:](v12, "lookup:options:queue:block:", v11, 32LL * (v10 != 0), v13, v14);
  objc_release(v13);
  objc_release(v12);
  objc_destroyWeak(&v15);
  objc_destroyWeak(&location);
  objc_release(v11);
  objc_release(v7);
  objc_release(v6);
}
