// -[DLWServerManager _removeServerObject:] @ 0x10006dab4
void __cdecl -[DLWServerManager _removeServerObject:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x20
  DLWServerIndexManager *v5; // x21
  NSMutableSet *v6; // x21
  void *v7; // x22
  NSMutableDictionary *v8; // x19
  void *v9; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager indexManager](self, "indexManager"));
  -[DLWServerIndexManager removeServer:](v5, "removeServer:", v4);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager deletedServerIds](self, "deletedServerIds"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
  -[NSMutableSet addObject:](v6, "addObject:", v7);
  objc_release(v7);
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
  objc_release(v4);
  -[NSMutableDictionary removeObjectForKey:](v8, "removeObjectForKey:", v9);
  objc_release(v9);
  objc_release(v8);
}
