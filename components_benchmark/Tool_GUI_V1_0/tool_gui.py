#!/usr/bin/env python3
"""Manual bench interface for Arduino Tool Controller V4.0."""
import tkinter as tk
from tkinter import ttk, messagebox
import time
import math
import serial
from serial.tools import list_ports

KEYS = ('STATE','HOMED','SWITCH','POS_MM','ROLLER','PWM','ROLLER_SETTLING','RELAY','RELAY_MODE')
STATES = {'IDLE','SEARCH_HOME','BACKOFF','SLOW_APPROACH','CLEAR_SWITCH','MOVING','READY','ROLLER_RUNNING','HARVESTING','FAULT'}

class App:
    def __init__(self, root):
        self.root=root; self.port=None; self.rx=b''; self.frame={}; self.status={}
        self.last=0; self.next_poll=0; self.waiting=False; self.sent=0; self.version=False
        self.pending=None; self.closing=False; self.buttons={}
        root.title('Harvesting tool | GUI V1.0'); root.geometry('760x720'); root.minsize(650,650)
        panel=ttk.Frame(root,padding=12); panel.pack(fill='both',expand=True)
        ttk.Label(panel,text='HARVESTING TOOL  /  BENCH CONTROL',font=('TkDefaultFont',15,'bold')).pack(anchor='w')
        ttk.Label(panel,text='Unloaded relay only. Software STOP is not an emergency stop.',foreground='#a12626').pack(anchor='w',pady=5)
        bar=ttk.Frame(panel); bar.pack(fill='x',pady=5)
        self.device=tk.StringVar(value='/dev/ttyUSB0'); self.combo=ttk.Combobox(bar,textvariable=self.device,width=35); self.combo.pack(side='left')
        ttk.Button(bar,text='Refresh ports',command=self.scan).pack(side='left',padx=4)
        self.connect_button=ttk.Button(bar,text='Connect',command=self.toggle); self.connect_button.pack(side='left')
        self.link=tk.StringVar(value='Disconnected'); ttk.Label(panel,textvariable=self.link).pack(anchor='w')
        stat=ttk.LabelFrame(panel,text='Arduino reported status',padding=8); stat.pack(fill='x',pady=5)
        self.labels={k:tk.StringVar(value='UNKNOWN') for k in KEYS}
        for i,k in enumerate(KEYS):
            ttk.Label(stat,text=k.replace('_',' ')+':').grid(row=i//3*2,column=i%3,sticky='w',padx=8)
            ttk.Label(stat,textvariable=self.labels[k],font=('TkDefaultFont',11,'bold')).grid(row=i//3*2+1,column=i%3,sticky='w',padx=8,pady=(0,5))
            stat.columnconfigure(i%3,weight=1)
        controls=ttk.LabelFrame(panel,text='Manual controls',padding=8); controls.pack(fill='x',pady=5)
        self.target=tk.StringVar(value='15'); self.speed=tk.StringVar(value='128')
        ttk.Label(controls,text='Target (0-20 mm)').grid(row=0,column=0,sticky='w'); ttk.Entry(controls,textvariable=self.target,width=9).grid(row=0,column=1)
        self.button(controls,'GOTO',self.goto,0,2); self.button(controls,'HOME',lambda:self.command('HOME'),0,3)
        ttk.Label(controls,text='PWM (1-255)').grid(row=1,column=0,sticky='w'); ttk.Entry(controls,textvariable=self.speed,width=9).grid(row=1,column=1)
        self.button(controls,'Set speed',self.set_speed,1,2)
        self.button(controls,'ROLLER ON',lambda:self.command('ROLLER ON'),2,0); self.button(controls,'ROLLER OFF',lambda:self.command('ROLLER OFF'),2,1)
        self.button(controls,'RELAY ON',lambda:self.command('TRIMMER ON'),3,0); self.button(controls,'RELAY OFF',lambda:self.command('TRIMMER OFF'),3,1)
        self.button(controls,'RESET',lambda:self.command('RESET'),3,2); self.button(controls,'STATUS',lambda:self.poll(),3,3)
        for i in range(4): controls.columnconfigure(i,weight=1)
        self.stop=tk.Button(panel,text='STOP ALL - SOFTWARE',bg='#a12626',fg='white',font=('TkDefaultFont',13,'bold'),command=lambda:self.command('STOP',True)); self.stop.pack(fill='x',pady=6)
        self.notice=tk.StringVar(value='Connect with motor power off.'); ttk.Label(panel,textvariable=self.notice,wraplength=700).pack(anchor='w')
        logframe=ttk.LabelFrame(panel,text='Serial log (status polls omitted)',padding=4); logframe.pack(fill='both',expand=True,pady=5)
        self.log=tk.Text(logframe,height=9,wrap='word',state='disabled'); self.log.pack(side='left',fill='both',expand=True)
        scroll=ttk.Scrollbar(logframe,command=self.log.yview); scroll.pack(side='right',fill='y'); self.log.configure(yscrollcommand=scroll.set)
        self.scan(); self.update_controls(); root.protocol('WM_DELETE_WINDOW',self.close); root.after(40,self.tick)
    def button(self,parent,name,fn,r,c):
        b=ttk.Button(parent,text=name,command=fn); b.grid(row=r,column=c,sticky='ew',padx=3,pady=3); self.buttons[name]=b
    def scan(self):
        self.combo['values']=[p.device for p in list_ports.comports()]
    def record(self,line):
        self.log.configure(state='normal'); self.log.insert('end',time.strftime('%H:%M:%S ')+line+'\n')
        if int(self.log.index('end-1c').split('.')[0])>600: self.log.delete('1.0','101.0')
        self.log.see('end'); self.log.configure(state='disabled')
    def invalidate(self):
        self.status={}; self.frame={}; self.last=0
        for v in self.labels.values(): v.set('UNKNOWN')
    def toggle(self):
        if self.port:
            if not messagebox.askyesno('Disconnect','Motor power must be off and mechanism stationary. Disconnect?'): return
            self.disconnect(); return
        if not messagebox.askyesno('Bench preparation','Confirm motor power is OFF and trimmer physically disconnected. Opening USB may reset Arduino.'): return
        try:
            self.port=serial.Serial(self.device.get().strip(),9600,timeout=0,write_timeout=.2)
        except (serial.SerialException,OSError) as e: self.notice.set(str(e)); return
        self.rx=b''; self.invalidate(); self.version=False; self.waiting=False; self.pending=None
        self.next_poll=time.monotonic()+2.5; self.connect_button.configure(text='Disconnect'); self.link.set('Connected; checking V4.0 status'); self.record('USB opened')
    def disconnect(self):
        if self.port:
            try: self.port.close()
            except OSError: pass
        self.port=None; self.pending=None; self.waiting=False; self.invalidate(); self.link.set('Disconnected'); self.connect_button.configure(text='Connect'); self.update_controls()
    def lost(self,e):
        self.record('LINK ERROR: '+str(e)); self.disconnect(); self.notice.set('Link lost. Remove motor power independently; STOP delivery is not assured.')
    def write(self,cmd,quiet=False):
        if not self.port: return False
        try:
            data=(cmd+'\n').encode('ascii')
            if self.port.write(data)!=len(data): raise OSError('Partial serial write')
        except (serial.SerialException,OSError) as e: self.lost(e); return False
        if not quiet: self.record('TX '+cmd)
        return True
    def poll(self):
        if self.port and not self.waiting:
            self.frame={}; self.waiting=True; self.sent=time.monotonic()
            self.write('STATUS',True)
    def command(self,cmd,urgent=False):
        if not self.port: return
        if not urgent and cmd not in ('ROLLER OFF','TRIMMER OFF') and (not self.fresh() or self.pending): return
        if self.write(cmd):
            self.pending=(cmd,time.monotonic()); self.notice.set('Sent '+cmd+'; awaiting controller response'); self.update_controls()
    def goto(self):
        try: v=float(self.target.get()); assert math.isfinite(v) and 0<=v<=20
        except (ValueError,AssertionError): self.notice.set('Enter target from 0 to 20 mm.'); return
        self.command(f'GOTO {v:.3f}')
    def set_speed(self):
        try: v=int(self.speed.get()); assert 1<=v<=255
        except (ValueError,AssertionError): self.notice.set('Enter integer PWM from 1 to 255.'); return
        self.command(f'SPEED {v}')
    def fresh(self): return bool(self.port and self.status and time.monotonic()-self.last<2.5)
    def line(self,line):
        key,_,value=line.partition(' ')
        if key=='STATE' and value in STATES and self.waiting: self.frame={'STATE':value}; return
        if self.waiting and self.frame and key in KEYS:
            self.frame[key]=value
            if key=='RELAY_MODE':
                self.waiting=False
                if all(k in self.frame for k in KEYS) and value=='BENCH_TEST':
                    self.status=self.frame.copy(); self.last=time.monotonic(); self.link.set('Connected | V4-compatible bench status')
                    for k,v in self.status.items(): self.labels[k].set(v)
                self.frame={}; self.next_poll=time.monotonic()+.65
            return
        self.record('RX '+line)
        if line=='TOOL CONTROLLER V4.0': self.invalidate(); self.pending=None; self.waiting=False
        if key in ('OK','ERR','FAULT','EVENT'):
            self.notice.set(line); self.invalidate(); self.waiting=False; self.next_poll=time.monotonic()+.15
            if key in ('OK','ERR','FAULT'): self.pending=None
    def update_controls(self):
        s=self.status; ready=self.fresh() and not self.pending; state=s.get('STATE'); idle=ready and state in ('IDLE','READY') and s.get('ROLLER')=='OFF' and s.get('RELAY')=='OFF' and s.get('ROLLER_SETTLING')=='0'
        try: positive=float(s.get('POS_MM','nan'))>0
        except ValueError: positive=False
        at_target=ready and state=='READY' and s.get('HOMED')=='1' and positive and s.get('SWITCH')=='RELEASED' and idle
        enabled={'GOTO':idle,'HOME':idle,'Set speed':ready and state in ('IDLE','READY','ROLLER_RUNNING','HARVESTING'),'ROLLER ON':at_target,'RELAY ON':ready and state=='ROLLER_RUNNING' and s.get('ROLLER')=='ON' and s.get('RELAY')=='OFF' and positive and s.get('HOMED')=='1' and s.get('SWITCH')=='RELEASED','ROLLER OFF':bool(self.port),'RELAY OFF':bool(self.port),'RESET':ready and state=='FAULT' and s.get('ROLLER_SETTLING')=='0','STATUS':bool(self.port)}
        for k,b in self.buttons.items(): b.configure(state='normal' if enabled[k] else 'disabled')
        self.stop.configure(state='normal' if self.port else 'disabled')
    def tick(self):
        now=time.monotonic()
        if self.port:
            try:
                self.rx+=self.port.read(min(self.port.in_waiting,4096))
                while b'\n' in self.rx:
                    raw,self.rx=self.rx.split(b'\n',1); line=raw.decode('ascii',errors='replace').strip()
                    if line: self.line(line)
                if len(self.rx)>4096: raise OSError('Invalid serial stream')
            except (serial.SerialException,OSError) as e: self.lost(e)
            if self.port:
                if self.waiting and now-self.sent>2: self.waiting=False; self.invalidate(); self.next_poll=now+.2
                if self.pending and now-self.pending[1]>2.5:
                    self.pending=None; self.invalidate(); self.notice.set('Command response missing. Verify mechanism; remove motor power if uncertain.')
                if not self.waiting and now>=self.next_poll: self.poll()
                if self.last and not self.fresh(): self.invalidate(); self.notice.set('Status stale; motion controls disabled.')
        self.update_controls(); self.root.after(40,self.tick)
    def close(self):
        if self.port and not messagebox.askyesno('Exit','Confirm motor power OFF and mechanism stationary before closing. Exit?'): return
        self.disconnect(); self.root.destroy()

if __name__=='__main__':
    root=tk.Tk(); App(root); root.mainloop()
