// -[DLWCertIdentityTask addBlock:queue:] @ 0x100169bdc
void __cdecl -[DLWCertIdentityTask addBlock:queue:](DLWCertIdentityTask *self, SEL a2, id a3, id a4)
{
  id v6; // x22
  id v7; // x19
  __int64 v8; // x1
  _QWORD *v9; // x21
  void *v10; // x23
  void *v11; // x0
  NSMutableSet *v12; // x19

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v9 = (_QWORD *)objc_opt_new(&OBJC_CLASS___DLWCertIdentityTaskArgument, v8);
  v10 = objc_msgSend(v7, "copy");
  objc_release(v7);
  v11 = (void *)v9[2];
  v9[2] = v10;
  objc_release(v11);
  objc_release(v6);
  v9[3] = v6;
  v12 = objc_retainAutoreleasedReturnValue(-[DLWCertIdentityTask items](self, "items"));
  -[NSMutableSet addObject:](v12, "addObject:", v9);
  objc_release(v12);
  objc_release(v9);
}
