// hlslc PROFILE IN OUT: compile an HLSL file with D3DCompile, for running under Wine
#include <windows.h>
#include <d3dcompiler.h>
#include <stdio.h>
#include <stdlib.h>

int
main(int argc, char **argv)
{
	if(argc != 4){
		fprintf(stderr, "usage: hlslc PROFILE IN OUT\n");
		return 2;
	}
	FILE *in = fopen(argv[2], "rb");
	if(!in){
		fprintf(stderr, "cannot open %s\n", argv[2]);
		return 1;
	}
	fseek(in, 0, SEEK_END);
	long size = ftell(in);
	fseek(in, 0, SEEK_SET);
	char *source = malloc(size);
	fread(source, 1, size, in);
	fclose(in);

	ID3DBlob *code = NULL, *errors = NULL;
	HRESULT result = D3DCompile(source, size, argv[2], NULL, D3D_COMPILE_STANDARD_FILE_INCLUDE, "main", argv[1], 0, 0, &code, &errors);
	if(errors)
		fprintf(stderr, "%s", (char*)errors->lpVtbl->GetBufferPointer(errors));
	if(FAILED(result))
		return 1;

	FILE *out = fopen(argv[3], "wb");
	fwrite(code->lpVtbl->GetBufferPointer(code), 1, code->lpVtbl->GetBufferSize(code), out);
	fclose(out);
	return 0;
}
