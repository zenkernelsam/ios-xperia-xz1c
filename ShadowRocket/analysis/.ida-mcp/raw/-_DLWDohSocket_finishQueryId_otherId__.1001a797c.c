// -[DLWDohSocket finishQueryId:otherId:] @ 0x1001a797c size=0xe0
void __cdecl -[DLWDohSocket finishQueryId:otherId:](
        DLWDohSocket *self,
        SEL a2,
        unsigned __int16 a3,
        unsigned __int16 a4)
{
  unsigned int v4; // w20
  unsigned int v5; // w21
  NSMutableIndexSet *v7; // x22
  __int64 v8; // x23
  NSMutableIndexSet *v9; // x22
  NSMutableIndexSet *v10; // x21
  __int64 v11; // x20
  NSMutableIndexSet *v12; // x19

  v4 = a4;
  v5 = a3;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket querySet](self, "querySet"));
  v8 = __rev16(v5);
  -[NSMutableIndexSet removeIndex:](v7, "removeIndex:", v8);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](self, "h3QuerySet"));
  -[NSMutableIndexSet removeIndex:](v9, "removeIndex:", v8);
  objc_release(v9);
  if ( v5 != v4 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket querySet](self, "querySet"));
    v11 = __rev16(v4);
    -[NSMutableIndexSet removeIndex:](v10, "removeIndex:", v11);
    objc_release(v10);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](self, "h3QuerySet"));
    -[NSMutableIndexSet removeIndex:](v12, "removeIndex:", v11);
    objc_release(v12);
  }
}