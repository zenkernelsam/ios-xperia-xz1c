// -[DLWServer prepareRemoteECHWithQueue:block:] @ 0x1000add94
void __cdecl -[DLWServer prepareRemoteECHWithQueue:block:](DLWServer *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  void (__fastcall **v7)(_QWORD); // x20
  id v8; // x21
  id v9; // x22
  DLWDNSTunnel *v10; // x23
  _QWORD v11[4]; // [xsp+8h] [xbp-58h] BYREF
  id v12; // [xsp+28h] [xbp-38h]

  v6 = objc_retain(a3);
  v7 = (void (__fastcall **)(_QWORD))objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(objc_getAssociatedObject(self, &unk_100801558));
  if ( (unsigned int)objc_msgSend(v8, "hasValidECHConfig") )
  {
    if ( v7 )
      v7[2](v7);
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWServer serverECH](self, "serverECH"));
    v10 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
    v11[0] = _NSConcreteStackBlock;
    v11[1] = 3254779904LL;
    v11[2] = sub_1000ADEC4;
    v11[3] = &unk_10071A900;
    v12 = objc_retain(v7);
    -[DLWDNSTunnel lookupECH:queue:block:](v10, "lookupECH:queue:block:", v9, v6, v11);
    objc_release(v10);
    objc_release(v12);
    objc_release(v9);
  }
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
}
