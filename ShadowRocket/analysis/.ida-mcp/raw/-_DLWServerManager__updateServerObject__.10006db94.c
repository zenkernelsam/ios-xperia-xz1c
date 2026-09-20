// -[DLWServerManager _updateServerObject:] @ 0x10006db94
void __cdecl -[DLWServerManager _updateServerObject:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x20
  DLWServerIndexManager *v5; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager indexManager](self, "indexManager"));
  -[DLWServerIndexManager updateServer:](v5, "updateServer:", v4);
  objc_release(v4);
  objc_release(v5);
}
