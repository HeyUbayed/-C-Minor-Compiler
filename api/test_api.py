from fastapi.testclient import TestClient
from api.app import app, shutil

client = TestClient(app)
source = "int main(void){int x=2;return x-2;}"

def test_health():
    r=client.get('/api/health')
    assert r.status_code==200 and r.json()['api']=='ok'

def test_check():
    r=client.post('/api/check',json={'filename':'test.cm','source':source})
    assert r.status_code==200 and r.json()['ok'] is True

def test_stages():
    for stage in ('source','tokens','ast','semantic','symbols','student-ir','llvm-ir'):
        r=client.post(f'/api/stage/{stage}',json={'filename':'test.cm','source':source})
        assert r.status_code==200, (stage,r.text)
        data=r.json()
        assert data['ok'] is True, (stage,data)
        if stage=='llvm-ir':
            assert data['artifacts'] and 'define i32 @main' in data['artifacts'][0]['content']

def test_native_stages_report_backend_truthfully():
    for stage in ('assembly','object','executable'):
        r=client.post(f'/api/stage/{stage}',json={'filename':'test.cm','source':source})
        assert r.status_code==200
        data=r.json()
        if not shutil.which('llc'):
            assert data['ok'] is False and 'BACKEND_ERROR' in data['stderr']
        else:
            assert data['ok'] is True and data['artifacts']

def test_invalid_stage():
    r=client.post('/api/stage/not-a-stage',json={'filename':'test.cm','source':source})
    assert r.status_code==404

if __name__=='__main__':
    test_health();test_check();test_stages();test_native_stages_report_backend_truthfully();test_invalid_stage()
    print('API adapter smoke tests passed.')
