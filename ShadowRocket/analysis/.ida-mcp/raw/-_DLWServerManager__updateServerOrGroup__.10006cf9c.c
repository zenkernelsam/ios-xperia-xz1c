// -[DLWServerManager _updateServerOrGroup:] @ 0x10006cf9c
void __cdecl -[DLWServerManager _updateServerOrGroup:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x19
  DLWGroupManager *v5; // x20
  id v6; // x22
  id v7; // x22
  __int64 v8; // x0
  char isKindOfClass; // w23
  id v10; // x0
  id v11; // x22
  void *v12; // x23
  void *v13; // x24
  void *v14; // x25
  __int64 v15; // x0
  char v16; // w23
  id v17; // x22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(+[DLWGroupManager sharedInstance](&OBJC_CLASS___DLWGroupManager, "sharedInstance"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serverOrGroup](self, "serverOrGroup"));
  objc_release(v6);
  if ( !v6 )
  {
    if ( !-[DLWGroupManager enabled](v5, "enabled") )
      goto LABEL_13;
    goto LABEL_11;
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serverOrGroup](self, "serverOrGroup"));
  v8 = objc_opt_class(&OBJC_CLASS___DLWGroup);
  isKindOfClass = objc_opt_isKindOfClass(v7, v8);
  objc_release(v7);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serverOrGroup](self, "serverOrGroup"));
  v11 = v10;
  if ( (isKindOfClass & 1) != 0 )
  {
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "name"));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uppercaseString"));
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", v13));
    -[DLWServerManager setServerOrGroup:](self, "setServerOrGroup:", v14);
    objc_release(v14);
  }
  else
  {
    v15 = objc_opt_class(&OBJC_CLASS___DLWServer);
    v16 = objc_opt_isKindOfClass(v11, v15);
    objc_release(v11);
    if ( (v16 & 1) == 0 )
      goto LABEL_9;
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serverOrGroup](self, "serverOrGroup"));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "uuid"));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", v12));
    -[DLWServerManager setServerOrGroup:](self, "setServerOrGroup:", v13);
  }
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
LABEL_9:
  v17 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serverOrGroup](self, "serverOrGroup"));
  if ( v17 )
  {
LABEL_12:
    objc_release(v17);
    goto LABEL_13;
  }
  if ( -[DLWGroupManager enabled](v5, "enabled") )
  {
LABEL_11:
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("PROXY")));
    -[DLWServerManager setServerOrGroup:](self, "setServerOrGroup:", v17);
    goto LABEL_12;
  }
LABEL_13:
  objc_release(v5);
  objc_release(v4);
}
