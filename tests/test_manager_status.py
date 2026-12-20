"""Regression: Kraken's game-induced scan pause must allow the close offer."""
import ctypes as C,json,sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from preview import Engine,Observation,Core
sys.path.insert(0,str(Path(__file__).parent))
from test_closeflow import Flow

class ShadowEndpointTests(unittest.TestCase):
    def setUp(self):
        self.e=Engine()
        self.fn=self.e.lib.sk_shadow_endpoint
        self.fn.argtypes=[C.c_char_p]
        self.fn.restype=C.c_int

    def identify(self,state):
        return self.fn(json.dumps(state).encode())

    def test_distinguishes_the_two_services_on_port_10101(self):
        self.assertEqual(self.identify(dict(status=0,api_version=1,shadowmount_version="1.7beta12")),1)
        self.assertEqual(self.identify(dict(status=0,api_version=1,kraken_mount_version="0.6.0")),2)

    def test_refuses_unconfirmed_or_ambiguous_service_identity(self):
        for state in (dict(status=0),dict(status=1,shadowmount_version="1.7beta12"),
                      dict(status=0,shadowmount_version="unknown"),
                      dict(status=0,shadowmount_version="1.7beta12",kraken_mount_version="0.6.0")):
            with self.subTest(state=state):
                self.assertEqual(self.identify(state),0)

class KrakenStatusTests(unittest.TestCase):
    def setUp(self):
        self.e=Engine();self.fn=self.e.lib.sk_kraken_status
        self.fn.argtypes=[C.c_char_p,C.POINTER(C.c_int),C.POINTER(C.c_int),C.c_int]
        self.value=dict(version='0.4.4',running=['PPSA07810'],paused=True,busy=False,waiting=None,install=dict(count=9,percent=None,running=False))
    def parse(self,value=None,allow_shadow_wait=False):
        ready=C.c_int();game=C.c_int()
        busy=self.fn(json.dumps(self.value if value is None else value).encode(),C.byref(ready),C.byref(game),allow_shadow_wait)
        return ready.value,busy,game.value
    def test_actual_crisis_core_response_allows_close_not_plain_switch(self):
        self.assertEqual(self.parse(),(1,0,1))
        o=self.e.obs;o.shadow=0;o.kraken=1;o.shadow_ready=0;o.kraken_ready=1
        o.known,o.operation_busy,o.game_busy=self.parse()
        self.assertEqual(self.e.lib.sk_request(C.byref(self.e.core),C.byref(o),1),409)
        self.e.lib.sk_close_begin.argtypes=[C.POINTER(Flow),C.POINTER(Core),C.POINTER(Observation),C.c_int,C.c_uint32,C.c_char_p]
        self.assertEqual(self.e.lib.sk_close_begin(C.byref(Flow()),C.byref(self.e.core),C.byref(o),1,123,b'PPSA07810'),202)
    def test_available_packages_are_not_install_jobs(self):
        self.value.update(running=[],paused=False);self.assertEqual(self.parse(),(1,0,0))
    def test_real_scan_or_install_remains_busy_even_with_game(self):
        self.value['busy']=True;self.assertEqual(self.parse(),(1,1,1))
        self.value['busy']=False;self.value['install']['running']=True;self.assertEqual(self.parse(),(1,1,1))
    def test_unknown_or_waiting_state_is_not_ready(self):
        for key in ['version','running','paused','busy','waiting','install']:
            v=self.value.copy();del v[key];self.assertEqual(self.parse(v)[:2],(0,1),key)
        self.value['waiting']='shadowmount';self.assertEqual(self.parse()[:2],(0,1))
    def test_idle_kraken_wait_allows_keeping_kraken_in_a_verified_pair(self):
        state=dict(version='0.6.0',running=[],paused=False,busy=False,
                   waiting='shadowmount',install=dict(running=False))
        self.assertEqual(self.parse(state),(0,1,0))
        o=self.e.obs
        o.known=o.shadow=o.kraken=o.shadow_ready=1
        o.kraken_ready,o.operation_busy,o.game_busy=self.parse(state,allow_shadow_wait=True)
        self.assertEqual((o.kraken_ready,o.operation_busy,o.game_busy),(1,0,0))
        self.assertEqual(self.e.lib.sk_request_keep(C.byref(self.e.core),C.byref(o),2),202)
        # Once ShadowMount exits, Kraken must leave its waiting state.
        self.assertEqual(self.parse({**state,'waiting':None}),(1,0,0))
    def test_shadow_wait_cannot_hide_work_or_accept_an_unknown_wait(self):
        state=dict(version='0.6.0',running=[],paused=False,busy=False,
                   waiting='shadowmount',install=dict(running=False))
        for change in (dict(busy=True),dict(install=dict(running=True)),
                       dict(running=['PPSA07810'],paused=True),dict(waiting='other')):
            with self.subTest(change=change):
                self.assertEqual(self.parse({**state,**change},allow_shadow_wait=True)[:2],(0,1))
    def test_malformed_flags_ids_and_pause_mismatch_fail_closed(self):
        for change in [dict(paused=False),dict(paused='true'),dict(busy='false'),dict(running=['garbage']),dict(running=[{}]),dict(running=[]),dict(install=dict(running='false'))]:
            v={**self.value,**change};self.assertEqual(self.parse(v)[:2],(0,1),change)

if __name__=='__main__':unittest.main(verbosity=2)
