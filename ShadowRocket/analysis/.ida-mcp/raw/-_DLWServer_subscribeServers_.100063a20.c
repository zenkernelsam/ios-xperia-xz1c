// -[DLWServer subscribeServers] @ 0x100063a20
id __cdecl -[DLWServer subscribeServers](DLWServer *self, SEL a2)
{
  unsigned int v3; // w21
  id v4; // x0
  void *v5; // x20
  __int64 (__fastcall *v6)(int, id); // x8
  void ***v7; // x3
  void *v8; // x19
  void **v10; // [xsp+0h] [xbp-70h] BYREF
  void **v11; // [xsp+28h] [xbp-48h] BYREF

  v3 = -[DLWServer isVirtual](self, "isVirtual");
  v4 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  v5 = v4;
  if ( v3 )
  {
    v11 = _NSConcreteStackBlock;
    v6 = sub_100063ADC;
    v7 = &v11;
  }
  else
  {
    v10 = _NSConcreteStackBlock;
    v6 = sub_100063BB0;
    v7 = &v10;
  }
  v7[1] = (void **)3254779904LL;
  v7[2] = (void **)v6;
  v7[3] = (void **)&unk_100719DA8;
  v7[4] = (void **)&self->super.isa;
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "filteredServersWithOption:block:", 2, v10));
  objc_release(v5);
  return objc_autoreleaseReturnValue(v8);
}
