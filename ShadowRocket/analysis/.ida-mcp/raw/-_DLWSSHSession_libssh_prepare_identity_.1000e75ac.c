// -[DLWSSHSession libssh_prepare_identity] @ 0x1000e75ac size=0x2a8
bool __cdecl -[DLWSSHSession libssh_prepare_identity](DLWSSHSession *self, SEL a2)
{
  DLWServer *v3; // x20
  NSString *v4; // x19
  DLWIdentityFile *v5; // x20
  NSData *v6; // x22
  NSUInteger v7; // x23
  NSData *v8; // x22
  id v9; // x23
  NSData *v10; // x24
  __CFString *v11; // x0
  __CFString *v12; // x25
  __CFString *v13; // x23
  OS_dispatch_queue *v14; // x24
  double Current; // d0
  void *v16; // x21
  OS_dispatch_queue *v17; // x24
  __CFString *v18; // x23
  NSData *v19; // x22
  NSObject *v20; // x21
  bool v21; // w21
  double v23; // [xsp+8h] [xbp-98h]
  _QWORD block[4]; // [xsp+10h] [xbp-90h] BYREF
  id v25; // [xsp+30h] [xbp-70h]
  id v26; // [xsp+38h] [xbp-68h]
  id v27; // [xsp+40h] [xbp-60h]
  id v28[2]; // [xsp+48h] [xbp-58h] BYREF
  id location; // [xsp+58h] [xbp-48h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer path](v3, "path"));
  objc_release(v3);
  if ( !-[NSString length](v4, "length") || self->authIdentity || (self->flags & 0x200) != 0 )
  {
    v21 = 1;
  }
  else
  {
    v5 = -[DLWIdentityFile initWithName:](objc_alloc(&OBJC_CLASS___DLWIdentityFile), "initWithName:", v4);
    if ( -[DLWIdentityFile isAvailable](v5, "isAvailable")
      && (v6 = objc_retainAutoreleasedReturnValue(-[DLWIdentityFile data](v5, "data")),
          v7 = -[NSData length](v6, "length"),
          objc_release(v6),
          v7) )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWIdentityFile data](v5, "data"));
      v9 = objc_alloc((Class)&OBJC_CLASS___NSString);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWIdentityFile password](v5, "password"));
      v11 = (__CFString *)objc_msgSend(v9, "initWithData:encoding:", v10, 4);
      v12 = v11;
      if ( !v11 )
        v11 = &stru_100735290;
      v13 = objc_retain(v11);
      objc_release(v12);
      objc_release(v10);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
      objc_initWeak(&location, self);
      -[DLWSSHSession setIdentityFile:](self, "setIdentityFile:", v5);
      self->flags |= 0x200u;
      Current = CFAbsoluteTimeGetCurrent();
      if ( qword_100801638 != -1 )
      {
        v23 = Current;
        sub_100521478();
        Current = v23;
      }
      v16 = (void *)qword_100801630;
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1000E786C;
      block[3] = &unk_10071B608;
      v25 = v8;
      v26 = v13;
      v28[1] = *(id *)&Current;
      v27 = v14;
      v17 = objc_retain(v14);
      v18 = objc_retain(v13);
      v19 = objc_retain(v8);
      v20 = objc_retain(v16);
      objc_copyWeak(v28, &location);
      dispatch_async(v20, block);
      objc_release(v20);
      objc_destroyWeak(v28);
      objc_release(v27);
      objc_release(v26);
      objc_release(v25);
      objc_release(v17);
      objc_release(v18);
      objc_release(v19);
      objc_destroyWeak(&location);
      v21 = 1;
    }
    else
    {
      v21 = 0;
    }
    objc_release(v5);
  }
  objc_release(v4);
  return v21;
}