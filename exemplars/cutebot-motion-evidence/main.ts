// ROBOT_EDU | Did the robot do what you told it? | v0.1
// BBC micro:bit V2 + original ELECFREAKS Smart Cutebot, not Cutebot Pro.
// Extensions: github:elecfreaks/pxt-cutebot and datalogger.
// Floor trial: A = 25 command units, B = 40, A+B cancels if stationary.
// Both wheels get the same command. These numbers are not measured speed.

const REST = 0
const DRIVE = 1
const COAST = 2
const END = 3
const BASE_MS = 600
const DRIVE_MS = 1200
const COAST_MS = 600
const SAMPLE_MS = 100

let busy = false
let active = false
let canceled = false
let logFull = false
let trial = 0
let t: number[] = []
let p: number[] = []
let x: number[] = []
let y: number[] = []
let z: number[] = []

cuteBot.stopcar()
datalogger.includeTimestamp(FlashLogTimeStampFormat.None)
datalogger.setColumns(["trial", "command", "t_ms", "phase", "x_mg", "y_mg", "z_mg"])
datalogger.onLogFull(function () {
    logFull = true
    cuteBot.stopcar()
})
basic.showIcon(IconNames.Square)

function capture(timeMs: number, phase: number) {
    t.push(timeMs)
    p.push(phase)
    x.push(input.acceleration(Dimension.X))
    y.push(input.acceleration(Dimension.Y))
    z.push(input.acceleration(Dimension.Z))
}

function writeRow(id: number, command: number, timeMs: number, phase: number, ax: number, ay: number, az: number) {
    datalogger.logData([
        datalogger.createCV("trial", id),
        datalogger.createCV("command", command),
        datalogger.createCV("t_ms", timeMs),
        datalogger.createCV("phase", phase),
        datalogger.createCV("x_mg", ax),
        datalogger.createCV("y_mg", ay),
        datalogger.createCV("z_mg", az)
    ])
}

function runTrial(command: number) {
    if (busy) return
    if (logFull) {
        basic.showIcon(IconNames.No)
        return
    }

    busy = true
    active = true
    canceled = false
    cuteBot.stopcar()
    basic.showIcon(IconNames.Diamond, 0)
    basic.pause(2000) // Let go, step clear and let the chassis settle.
    basic.clearScreen()

    t = []
    p = []
    x = []
    y = []
    z = []
    let phase = REST
    let start = input.runningTime()
    let deadline = BASE_MS
    let next = 0
    let elapsed = 0

    while (!canceled && !logFull) {
        elapsed = input.runningTime() - start
        let changed = false
        if (elapsed >= deadline) {
            if (phase == REST) {
                cuteBot.motors(command, command)
                phase = DRIVE
                elapsed = input.runningTime() - start
                deadline = elapsed + DRIVE_MS
                changed = true
            } else if (phase == DRIVE) {
                cuteBot.stopcar()
                phase = COAST
                elapsed = input.runningTime() - start
                deadline = elapsed + COAST_MS
                changed = true
            } else {
                break
            }
        }
        if (changed || elapsed >= next) {
            capture(elapsed, phase)
            next = elapsed + SAMPLE_MS
        }
        basic.pause(5)
    }

    cuteBot.stopcar()
    active = false
    if (!canceled && !logFull) {
        trial += 1
        for (let i = 0; i < t.length && !logFull; i++) {
            writeRow(trial, command, t[i], p[i], x[i], y[i], z[i])
            basic.pause(1) // Allow the log-full handler to run before the next write.
        }
        if (!logFull) {
            writeRow(trial, command, elapsed, END, 0, 0, 0)
            basic.pause(1)
        }
    }
    if (canceled || logFull) {
        basic.showIcon(IconNames.No)
    } else {
        basic.showIcon(IconNames.Yes, 0)
    }
    busy = false
}

input.onButtonPressed(Button.A, function () { runTrial(25) })
input.onButtonPressed(Button.B, function () { runTrial(40) })
input.onButtonPressed(Button.AB, function () {
    if (active) {
        canceled = true
        cuteBot.stopcar()
    }
})
