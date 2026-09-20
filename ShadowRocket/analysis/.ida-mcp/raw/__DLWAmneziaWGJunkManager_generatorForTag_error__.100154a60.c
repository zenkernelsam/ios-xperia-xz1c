// +[DLWAmneziaWGJunkManager generatorForTag:error:] @ 0x100154a60
id __cdecl +[DLWAmneziaWGJunkManager generatorForTag:error:](id a1, SEL a2, id a3, id *a4)
{
  id v6; // x19
  void *v7; // x22
  unsigned int v8; // w23
  DLWRandomBytesGenerator *v9; // x22
  DLWRandomBytesGenerator *v10; // x20
  DLWRandomBytesGenerator *v11; // x0
  void *v12; // x21
  unsigned int v13; // w22
  void *v14; // x21
  void *v15; // x22
  int v16; // w3
  int v17; // w4
  int v18; // w5
  int v19; // w6
  int v20; // w7
  __CFString *v21; // x2
  int v22; // w0
  int v23; // w1
  void *v24; // x21
  unsigned int v25; // w22
  void *v26; // x21
  void *v27; // x22
  void *v28; // x21
  unsigned int v29; // w22
  DLWRandomBytesGenerator *v30; // x21
  void *v31; // x22
  int v32; // w3
  int v33; // w4
  int v34; // w5
  int v35; // w6
  int v36; // w7
  int v37; // w0
  int v38; // w1
  __objc2_class *v39; // x0
  void *v40; // x21
  unsigned int v41; // w22
  void *v42; // x22
  void *v44; // x21
  unsigned int v45; // w22
  void *v46; // x22
  void *v47; // x21
  int v48; // w3
  int v49; // w4
  int v50; // w5
  int v51; // w6
  int v52; // w7
  char v53; // [xsp+0h] [xbp-40h]

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "name"));
  v8 = (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("b"));
  objc_release(v7);
  if ( !v8 )
  {
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "name"));
    v13 = (unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("c"));
    objc_release(v12);
    if ( v13 )
    {
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "param"));
      v15 = objc_msgSend(v14, "length");
      objc_release(v14);
      if ( v15 )
      {
        v21 = CFSTR("counter param needs to be empty");
        v22 = (int)a4;
        v23 = 20;
LABEL_10:
        sub_100153C48(v22, v23, v21, v16, v17, v18, v19, v20, v53);
LABEL_11:
        v10 = 0;
        goto LABEL_21;
      }
      v39 = &OBJC_CLASS___DLWPacketCounterGenerator;
      goto LABEL_20;
    }
    v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "name"));
    v25 = (unsigned int)objc_msgSend(v24, "isEqualToString:", CFSTR("t"));
    objc_release(v24);
    if ( v25 )
    {
      v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "param"));
      v27 = objc_msgSend(v26, "length");
      objc_release(v26);
      if ( v27 )
      {
        v21 = CFSTR("timestamp param needs to be empty");
        v22 = (int)a4;
        v23 = 21;
        goto LABEL_10;
      }
      v39 = &OBJC_CLASS___DLWTimestampGenerator;
LABEL_20:
      v10 = (DLWRandomBytesGenerator *)objc_alloc_init(v39);
      goto LABEL_21;
    }
    v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "name"));
    v29 = (unsigned int)objc_msgSend(v28, "isEqualToString:", CFSTR("r"));
    objc_release(v28);
    if ( v29 )
    {
      v30 = objc_alloc_init(&OBJC_CLASS___DLWRandomBytesGenerator);
      v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "param"));
      -[DLWRandomGeneratorBase setSize:](v30, "setSize:", objc_msgSend(v31, "integerValue"));
      objc_release(v31);
      if ( -[DLWRandomGeneratorBase size](v30, "size") >= 0x3E9 )
      {
        v37 = (int)a4;
        v38 = 22;
LABEL_25:
        sub_100153C48(v37, v38, CFSTR("size must be less than 1000"), v32, v33, v34, v35, v36, v53);
        v10 = 0;
LABEL_27:
        v11 = v30;
        goto LABEL_3;
      }
    }
    else
    {
      v40 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "name"));
      v41 = (unsigned int)objc_msgSend(v40, "isEqualToString:", CFSTR("rc"));
      objc_release(v40);
      if ( v41 )
      {
        v30 = objc_alloc_init(&OBJC_CLASS___DLWRandomASCIIGenerator);
        v42 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "param"));
        -[DLWRandomGeneratorBase setSize:](v30, "setSize:", objc_msgSend(v42, "integerValue"));
        objc_release(v42);
        if ( -[DLWRandomGeneratorBase size](v30, "size") >= 0x3E9 )
        {
          v37 = (int)a4;
          v38 = 23;
          goto LABEL_25;
        }
      }
      else
      {
        v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "name"));
        v45 = (unsigned int)objc_msgSend(v44, "isEqualToString:", CFSTR("rd"));
        objc_release(v44);
        if ( !v45 )
        {
          v47 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "name"));
          sub_100153C48((int)a4, 25, CFSTR("invalid tag: %@"), v48, v49, v50, v51, v52, (char)v47);
          objc_release(v47);
          goto LABEL_11;
        }
        v30 = objc_alloc_init(&OBJC_CLASS___DLWRandomDigitGenerator);
        v46 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "param"));
        -[DLWRandomGeneratorBase setSize:](v30, "setSize:", objc_msgSend(v46, "integerValue"));
        objc_release(v46);
        if ( -[DLWRandomGeneratorBase size](v30, "size") >= 0x3E9 )
        {
          v37 = (int)a4;
          v38 = 24;
          goto LABEL_25;
        }
      }
    }
    v10 = objc_retain(v30);
    goto LABEL_27;
  }
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "param"));
  v10 = (DLWRandomBytesGenerator *)objc_msgSend(a1, "newBytesGenerator:error:", v9, a4);
  v11 = v9;
LABEL_3:
  objc_release(v11);
LABEL_21:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v10);
}
