#pragma once

/**
 * @brief Skalierungsfaktoren für Einheiten, überwiegend zu SI-Basiseinheiten.
 * @note Die Faktoren sind float-Werte ohne automatische Einheitenprüfung.
 * Absolute Celsius- und Fahrenheitwerte werden mit den Temperaturfunktionen umgerechnet.
 */
namespace Units {

// SI prefixes
constexpr float quecto = 1e-30f;
constexpr float ronto = 1e-27f;
constexpr float yocto = 1e-24f;
constexpr float zepto = 1e-21f;
constexpr float atto = 1e-18f;
constexpr float femto = 1e-15f;
constexpr float pico = 1e-12f;
constexpr float nano = 1e-9f;
constexpr float micro = 1e-6f;
constexpr float milli = 1e-3f;
constexpr float centi = 1e-2f;
constexpr float deci = 1e-1f;
constexpr float deca = 1e1f;
constexpr float hecto = 1e2f;
constexpr float kilo = 1e3f;
constexpr float mega = 1e6f;
constexpr float giga = 1e9f;
constexpr float tera = 1e12f;
constexpr float peta = 1e15f;
constexpr float exa = 1e18f;
constexpr float zetta = 1e21f;
constexpr float yotta = 1e24f;
constexpr float ronna = 1e27f;
constexpr float quetta = 1e30f;

// Frequency, symbol rate and data (base: Hz, baud, bit)
constexpr float Hz = 1.0f;
constexpr float kHz = 1000.0f;
constexpr float MHz = 1000000.0f;
constexpr float GHz = 1000000000.0f;
constexpr float THz = 1000000000000.0f;
constexpr float Baud = 1.0f;
constexpr float kBaud = 1000.0f;
constexpr float MBaud = 1000000.0f;
constexpr float bit = 1.0f;
constexpr float kbit = 1000.0f;
constexpr float Mbit = 1000000.0f;
constexpr float Gbit = 1000000000.0f;
constexpr float Tbit = 1000000000000.0f;
constexpr float Byte = 8.0f * bit;
constexpr float kByte = 1000.0f * Byte;
constexpr float MByte = 1000.0f * kByte;
constexpr float GByte = 1000.0f * MByte;
constexpr float TByte = 1000.0f * GByte;
constexpr float KiB = 1024.0f * Byte;
constexpr float MiB = 1024.0f * KiB;
constexpr float GiB = 1024.0f * MiB;
constexpr float TiB = 1024.0f * GiB;
constexpr float bps = bit;
constexpr float kbps = kbit;
constexpr float Mbps = Mbit;
constexpr float Gbps = Gbit;

// Time factors
constexpr float sec = 1.0f;
constexpr float minute = 60.0f * sec;
constexpr float hour = 60.0f * minute;
constexpr float day = 24.0f * hour;
constexpr float week = 7.0f * day;

// Time and sub-Hz
constexpr float ps = pico * sec;
constexpr float ns = nano * sec;
constexpr float us = micro * sec;
constexpr float ms = milli * sec;
constexpr float mHz = milli * Hz;
constexpr float uHz = micro * Hz;

// Voltage
constexpr float V = 1.0f;
constexpr float nV = nano * V;
constexpr float uV = micro * V;
constexpr float mV = milli * V;
constexpr float kV = kilo * V;
constexpr float MV = mega * V;

// Current
constexpr float A = 1.0f;
constexpr float pA = pico * A;
constexpr float nA = nano * A;
constexpr float uA = micro * A;
constexpr float mA = milli * A;
constexpr float kA = kilo * A;

// Resistance
constexpr float Ohm = 1.0f;
constexpr float uOhm = micro * Ohm;
constexpr float mOhm = milli * Ohm;
constexpr float kOhm = kilo * Ohm;
constexpr float MOhm = mega * Ohm;
constexpr float GOhm = giga * Ohm;
constexpr float TOhm = tera * Ohm;

// Capacitance
constexpr float F = 1.0f;
constexpr float fF = femto * F;
constexpr float pF = pico * F;
constexpr float nF = nano * F;
constexpr float uF = micro * F;
constexpr float mF = milli * F;

// Inductance
constexpr float H = 1.0f;
constexpr float pH = pico * H;
constexpr float nH = nano * H;
constexpr float uH = micro * H;
constexpr float mH = milli * H;
constexpr float kH = kilo * H;

// Power
constexpr float W = 1.0f;
constexpr float nW = nano * W;
constexpr float uW = micro * W;
constexpr float mW = milli * W;
constexpr float kW = kilo * W;
constexpr float MW = mega * W;
constexpr float GW = giga * W;

// Energy
constexpr float J = 1.0f;
constexpr float uJ = micro * J;
constexpr float mJ = milli * J;
constexpr float kJ = kilo * J;
constexpr float MJ = mega * J;
constexpr float GJ = giga * J;

// Charge
constexpr float C = 1.0f;
constexpr float pC = pico * C;
constexpr float nC = nano * C;
constexpr float microCoulomb = micro * C;
constexpr float mC = milli * C;
constexpr float kC = kilo * C;

// Conductance
constexpr float S = 1.0f;
constexpr float nS = nano * S;
constexpr float uS = micro * S;
constexpr float mS = milli * S;
constexpr float kS = kilo * S;

// Magnetic flux
constexpr float Wb = 1.0f;
constexpr float nWb = nano * Wb;
constexpr float uWb = micro * Wb;
constexpr float mWb = milli * Wb;

// Magnetic flux density
constexpr float T = 1.0f;
constexpr float nT = nano * T;
constexpr float uT = micro * T;
constexpr float mT = milli * T;

// Force
constexpr float N = 1.0f;
constexpr float uN = micro * N;
constexpr float mN = milli * N;
constexpr float kN = kilo * N;
constexpr float MN = mega * N;

// Pressure
constexpr float Pa = 1.0f;
constexpr float mPa = milli * Pa;
constexpr float kPa = kilo * Pa;
constexpr float MPa = mega * Pa;
constexpr float GPa = giga * Pa;

// Length
constexpr float m = 1.0f;
constexpr float pm = pico * m;
constexpr float nm = nano * m;
constexpr float um = micro * m;
constexpr float mm = milli * m;
constexpr float cm = centi * m;
constexpr float dm = deci * m;
constexpr float km = kilo * m;

// Mass
constexpr float g = 0.001f;
constexpr float ng = nano * g;
constexpr float ug = micro * g;
constexpr float mg = milli * g;
constexpr float kg = kilo * g;

// Temperature interval
constexpr float K = 1.0f;
constexpr float mK = milli * K;
constexpr float uK = micro * K;

// Illuminance
constexpr float lx = 1.0f;
constexpr float mlx = milli * lx;
constexpr float klx = kilo * lx;

// Luminous flux
constexpr float lm = 1.0f;
constexpr float mlm = milli * lm;
constexpr float klm = kilo * lm;

// Radioactive activity
constexpr float Bq = 1.0f;
constexpr float kBq = kilo * Bq;
constexpr float MBq = mega * Bq;
constexpr float GBq = giga * Bq;

// Absorbed dose
constexpr float Gy = 1.0f;
constexpr float uGy = micro * Gy;
constexpr float mGy = milli * Gy;

// Equivalent dose
constexpr float Sv = 1.0f;
constexpr float uSv = micro * Sv;
constexpr float mSv = milli * Sv;

// Geometry and volume
constexpr float pi = 3.14159265358979323846f;
constexpr float rad = 1.0f;
constexpr float deg = pi / 180.0f;
constexpr float turn = 2.0f * pi;
constexpr float sr = 1.0f;
constexpr float mm2 = mm * mm;
constexpr float cm2 = cm * cm;
constexpr float m2 = m * m;
constexpr float km2 = km * km;
constexpr float ha = 10000.0f * m2;
constexpr float mm3 = mm * mm * mm;
constexpr float cm3 = cm * cm * cm;
constexpr float m3 = m * m * m;
constexpr float L = 0.001f * m3;
constexpr float mL = milli * L;
constexpr float uL = micro * L;
constexpr float inch = 0.0254f * m;
constexpr float foot = 12.0f * inch;
constexpr float yard = 3.0f * foot;
constexpr float mile = 1609.344f * m;

// Engineering units
constexpr float Wh = W * hour;
constexpr float kWh = kW * hour;
constexpr float MWh = MW * hour;
constexpr float Ah = A * hour;
constexpr float mAh = mA * hour;
constexpr float uAh = uA * hour;
constexpr float VA = 1.0f;
constexpr float kVA = kilo * VA;
constexpr float var = 1.0f;
constexpr float kvar = kilo * var;
constexpr float bar = 100000.0f * Pa;
constexpr float mbar = milli * bar;
constexpr float atm = 101325.0f * Pa;
constexpr float psi = 6894.757293168f * Pa;
constexpr float Nm = N * m;
constexpr float kNm = kN * m;
constexpr float rpm = turn / minute;
constexpr float rps = turn / sec;
constexpr float kmh = km / hour;
constexpr float knot = 1852.0f * m / hour;
constexpr float g0 = 9.80665f * m / (sec * sec);
constexpr float tonne = 1000.0f * kg;
constexpr float cal = 4.184f * J;
constexpr float kcal = 1000.0f * cal;
constexpr float eV = 1.602176634e-19f * J;
constexpr float keV = kilo * eV;
constexpr float MeV = mega * eV;
constexpr float percent = 0.01f;
constexpr float permille = 0.001f;
constexpr float ppm = 1e-6f;
constexpr float ppb = 1e-9f;
constexpr float cd = 1.0f;
constexpr float mol = 1.0f;
constexpr float mmol = milli * mol;
constexpr float kat = 1.0f;
constexpr float degC = K; ///< Faktor für eine Temperaturdifferenz in Grad Celsius.

/**
 * @brief Rechnet eine absolute Temperatur von Grad Celsius in Kelvin um.
 * @param value Temperatur in Grad Celsius.
 * @return Temperatur in Kelvin. 0 °C entsprechen etwa 273,15 K.
 */
constexpr float CelsiusToKelvin(float value) {
  return value + 273.15f;
}
/**
 * @brief Rechnet eine absolute Temperatur von Kelvin in Grad Celsius um.
 * @param value Temperatur in Kelvin.
 * @return Temperatur in Grad Celsius.
 */
constexpr float KelvinToCelsius(float value) {
  return value - 273.15f;
}
/**
 * @brief Rechnet eine absolute Temperatur von Grad Fahrenheit in Kelvin um.
 * @param value Temperatur in Grad Fahrenheit.
 * @return Temperatur in Kelvin. 32 °F entsprechen etwa 273,15 K.
 */
constexpr float FahrenheitToKelvin(float value) {
  return (value + 459.67f) * 5.0f / 9.0f;
}
/**
 * @brief Rechnet eine absolute Temperatur von Kelvin in Grad Fahrenheit um.
 * @param value Temperatur in Kelvin.
 * @return Temperatur in Grad Fahrenheit.
 */
constexpr float KelvinToFahrenheit(float value) {
  return value * 9.0f / 5.0f - 459.67f;
}
// Logarithmic units (dB, dBm, pH) are deliberately not scalar factors.
} // namespace Units
