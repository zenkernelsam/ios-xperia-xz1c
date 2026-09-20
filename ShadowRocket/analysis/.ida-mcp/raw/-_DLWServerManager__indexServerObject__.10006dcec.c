// -[DLWServerManager _indexServerObject:] @ 0x10006dcec
void __cdecl -[DLWServerManager _indexServerObject:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x20
  DLWServerIndexManager *v5; // x21
  NSMutableDictionary *v6; // x21
  void *v7; // x22
  NSMutableSet *v8; // x19
  void *v9; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager indexManager](self, "indexManager"));
  -[DLWServerIndexManager addServer:](v5, "addServer:", v4);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v6, "setObject:forKeyedSubscript:", v4, v7);
  objc_release(v7);
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServerManager deletedServerIds](self, "deletedServerIds"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
  objc_release(v4);
  -[NSMutableSet removeObject:](v8, "removeObject:", v9);
  objc_release(v9);
  objc_release(v8);
}
