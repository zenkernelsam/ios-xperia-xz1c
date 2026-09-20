// -[DLWServerManager _addServerObject:] @ 0x10006dbe4
void __cdecl -[DLWServerManager _addServerObject:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x19
  DLWServerIndexManager *v5; // x21
  NSMutableDictionary *v6; // x21
  void *v7; // x22
  NSMutableSet *v8; // x21
  void *v9; // x22
  NSMutableArray *v10; // x20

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
  -[NSMutableSet removeObject:](v8, "removeObject:", v9);
  objc_release(v9);
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  -[NSMutableArray addObject:](v10, "addObject:", v4);
  objc_release(v4);
  objc_release(v10);
}
