#include <iostream>
#include <fstream>
#include <cstring>
#include <cmath>
#include <iomanip>
#include <stdexcept>

using namespace std;

struct Producto {
    int codigo;
    char nombre[50];
    float precio;
    int stock;
    int ventasAcumuladas;
    bool activo;
};

struct DetalleVenta {
    int codigoProducto;
    int cantidad;
    float subtotalDetalle;
};

struct Venta {
    int idVenta;
    int dia;
    int mes;
    DetalleVenta detalles[10];
    int cantidadDetalles;
    float subtotalGeneral;
    float descuento;
    float iva;
    float total;
};

void registrarProducto();
void listarProductos(int criterioOrden, bool ascendente);
int buscarPorCodigo(int cod);
int buscarPorNombre(const char* nom);
void actualizarStockPrecio(int opcion);
void eliminarProducto();
void crearVenta();
void reporteEstadistico();
void reiniciarInventario();
void exportarReporteTXT();
void mostrarCreador();
int validarEntero(string mensaje);

const char FILE_PRODUCTOS[] = "productos.dat";
const char FILE_VENTAS[] = "ventas.dat";
const float IVA_VALOR = 0.12;

void mostrarCreador() {
    cout << "============================================\n";
    cout << "  SISTEMA DE GESTIÓN DE VENTAS\n";
    cout << "  Creador: Kevin Andrés Rivas Velásquez\n";
    cout << "  Carnet: 9941-25-2561\n";
    cout << "============================================\n\n";
}

int validarEntero(string mensaje) {
    string entrada;
    int numero;
    while (true) {
        cout << mensaje;
        cin >> entrada;
        try {
            size_t posicion;
            numero = stoi(entrada, &posicion);
            if (posicion != entrada.length()) throw invalid_argument("");
            if (numero < 0) throw out_of_range("");
            return numero;
        } catch (...) {
            cout << "[-] Entrada inválida. Ingrese un número entero positivo.\n";
        }
    }
}

float validarFloat(string mensaje) {
    string entrada;
    float numero;
    while (true) {
        cout << mensaje;
        cin >> entrada;
        try {
            size_t posicion;
            numero = stof(entrada, &posicion);
            if (posicion != entrada.length()) throw invalid_argument("");
            if (numero <= 0) throw out_of_range("");
            return numero;
        } catch (...) {
            cout << "[-] Entrada inválida. Ingrese un valor numérico positivo.\n";
        }
    }
}

void registrarProducto() {
    try {
        ofstream archivo(FILE_PRODUCTOS, ios::binary | ios::app);
        if (!archivo) throw runtime_error("No se pudo abrir el archivo de productos.");

        Producto p;
        p.codigo = validarEntero("Ingrese código del producto: ");
        
        if (buscarPorCodigo(p.codigo) != -1) {
            cout << "[-] El código ya existe.\n";
            archivo.close();
            return;
        }

        cout << "Ingrese nombre del producto: ";
        cin.ignore();
        cin.getline(p.nombre, 50);
        p.precio = validarFloat("Ingrese precio: ");
        p.stock = validarEntero("Ingrese stock inicial: ");
        p.ventasAcumuladas = 0;
        p.activo = true;

        archivo.write(reinterpret_cast<char*>(&p), sizeof(Producto));
        archivo.close();
        cout << "[+] Producto registrado con éxito.\n";
    } catch (const exception& e) {
        cout << "[-] Error: " << e.what() << endl;
    }
}

int buscarPorCodigo(int cod) {
    ifstream archivo(FILE_PRODUCTOS, ios::binary);
    if (!archivo) return -1;

    Producto p;
    int pos = 0;
    while (archivo.read(reinterpret_cast<char*>(&p), sizeof(Producto))) {
        if (p.activo && p.codigo == cod) {
            archivo.close();
            return pos;
        }
        pos++;
    }
    archivo.close();
    return -1;
}

int buscarPorNombre(const char* nom) {
    ifstream archivo(FILE_PRODUCTOS, ios::binary);
    if (!archivo) return -1;

    Producto p;
    int pos = 0;
    while (archivo.read(reinterpret_cast<char*>(&p), sizeof(Producto))) {
        if (p.activo && strcasecmp(p.nombre, nom) == 0) {
            archivo.close();
            return pos;
        }
        pos++;
    }
    archivo.close();
    return -1;
}

void ordenarArreglo(Producto arr[], int n, int criterio, bool asc) {
    if (criterio == 1) { 
        for (int i = 0; i < n - 1; i++) {
            for (int j = 0; j < n - i - 1; j++) {
                bool condicion = asc ? (arr[j].precio > arr[j + 1].precio) : (arr[j].precio < arr[j + 1].precio);
                if (condicion) swap(arr[j], arr[j + 1]);
            }
        }
    } else if (criterio == 2) {
        for (int i = 0; i < n - 1; i++) {
            int indiceMinMax = i;
            for (int j = i + 1; j < n; j++) {
                bool condicion = asc ? (arr[j].stock < arr[indiceMinMax].stock) : (arr[j].stock > arr[indiceMinMax].stock);
                if (condicion) indiceMinMax = j;
            }
            swap(arr[i], arr[indiceMinMax]);
        }
    } else {
        for (int i = 1; i < n; i++) {
            Producto llave = arr[i];
            int j = i - 1;
            while (j >= 0 && arr[j].ventasAcumuladas < llave.ventasAcumuladas) {
                arr[j + 1] = arr[j];
                j--;
            }
            arr[j + 1] = llave;
        }
    }
}

void listarProductos(int criterioOrden = 0, bool ascendente = true) {
    ifstream archivo(FILE_PRODUCTOS, ios::binary);
    if (!archivo) {
        cout << "[-] No hay productos registrados.\n";
        return;
    }

    Producto p;
    int n = 0;
    while (archivo.read(reinterpret_cast<char*>(&p), sizeof(Producto))) if (p.activo) n++;
    
    if (n == 0) {
        cout << "[-] No hay productos activos.\n";
        archivo.close();
        return;
    }

    Producto* arr = new Producto[n];
    archivo.clear();
    archivo.seekg(0, ios::beg);
    
    int i = 0;
    while (archivo.read(reinterpret_cast<char*>(&p), sizeof(Producto))) {
        if (p.activo) {
            arr[i] = p;
            i++;
        }
    }
    archivo.close();

    if (criterioOrden > 0) {
        ordenarArreglo(arr, n, criterioOrden, ascendente);
    }

    cout << "\n----------------------------------------------------------------------\n";
    cout << left << setw(10) << "CODIGO" << setw(25) << "NOMBRE" << setw(12) << "PRECIO" << setw(10) << "STOCK" << "V. ACUM\n";
    cout << "----------------------------------------------------------------------\n";
    for (int j = 0; j < n; j++) {
        cout << left << setw(10) << arr[j].codigo 
             << setw(25) << arr[j].nombre 
             << "Q. " << setw(10) << fixed << setprecision(2) << arr[j].precio 
             << setw(10) << arr[j].stock 
             << arr[j].ventasAcumuladas << endl;
    }
    delete[] arr;
}

void actualizarStockPrecio(int opcion) {
    try {
        int cod = validarEntero("Ingrese el código del producto a modificar: ");
        int pos = buscarPorCodigo(cod);
        if (pos == -1) throw runtime_error("Producto no encontrado.");

        fstream archivo(FILE_PRODUCTOS, ios::binary | ios::in | ios::out);
        archivo.seekg(pos * sizeof(Producto));
        Producto p;
        archivo.read(reinterpret_cast<char*>(&p), sizeof(Producto));

        if (opcion == 1) {
            int nuevoStock = validarEntero("Ingrese la nueva cantidad de stock: ");
            p.stock = nuevoStock;
        } else {
            float nuevoPrecio = validarFloat("Ingrese el nuevo precio: ");
            p.precio = nuevoPrecio;
        }

        archivo.seekp(pos * sizeof(Producto));
        archivo.write(reinterpret_cast<char*>(&p), sizeof(Producto));
        archivo.close();
        cout << "[+] Actualización realizada correctamente.\n";
    } catch (const exception& e) {
        cout << "[-] Error: " << e.what() << endl;
    }
}

void eliminarProducto() {
    try {
        int cod = validarEntero("Ingrese el código del producto a desactivar: ");
        int pos = buscarPorCodigo(cod);
        if (pos == -1) throw runtime_error("Producto no encontrado.");

        fstream archivo(FILE_PRODUCTOS, ios::binary | ios::in | ios::out);
        archivo.seekg(pos * sizeof(Producto));
        Producto p;
        archivo.read(reinterpret_cast<char*>(&p), sizeof(Producto));

        p.activo = false;

        archivo.seekp(pos * sizeof(Producto));
        archivo.write(reinterpret_cast<char*>(&p), sizeof(Producto));
        archivo.close();
        cout << "[+] Producto eliminado/desactivado lógicamente del sistema.\n";
    } catch (const exception& e) {
        cout << "[-] Error: " << e.what() << endl;
    }
}

void crearVenta() {
    try {
        Venta v;
        v.idVenta = validarEntero("Ingrese ID único de la venta: ");
        v.dia = validarEntero("Ingrese día actual (1-31): ");
        v.mes = validarEntero("Ingrese mes actual (1-12): ");
        v.cantidadDetalles = 0;
        v.subtotalGeneral = 0;

        int continuar = 1;
        int totalArticulos = 0;

        fstream archivoProd(FILE_PRODUCTOS, ios::binary | ios::in | ios::out);
        if (!archivoProd) throw runtime_error("No se puede acceder a la base de datos de productos.");

        while (continuar == 1 && v.cantidadDetalles < 10) {
            int cod = validarEntero("Código del producto a vender: ");
            int pos = buscarPorCodigo(cod);

            if (pos == -1) {
                cout << "[-] Producto no registrado o inactivo.\n";
                continue;
            }

            archivoProd.seekg(pos * sizeof(Producto));
            Producto p;
            archivoProd.read(reinterpret_cast<char*>(&p), sizeof(Producto));

            int cant = validarEntero("Cantidad a llevar: ");
            if (cant > p.stock) {
                cout << "[-] Stock insuficiente. Disponible: " << p.stock << endl;
                continue;
            }
            
            p.stock -= cant;
            p.ventasAcumuladas += cant;
            archivoProd.seekp(pos * sizeof(Producto));
            archivoProd.write(reinterpret_cast<char*>(&p), sizeof(Producto));

            v.detalles[v.cantidadDetalles].codigoProducto = p.codigo;
            v.detalles[v.cantidadDetalles].cantidad = cant;
            v.detalles[v.cantidadDetalles].subtotalDetalle = cant * p.precio;
            
            v.subtotalGeneral += v.detalles[v.cantidadDetalles].subtotalDetalle;
            totalArticulos += cant;
            v.cantidadDetalles++;

            continuar = validarEntero("¿Desea agregar otro producto? (1: Sí / 0: No): ");
        }
        archivoProd.close();

        float descPorcentaje = 0.0;
        if (v.subtotalGeneral > 500) descPorcentaje += 0.05;
        if (totalArticulos % 5 == 0 && totalArticulos > 0) descPorcentaje += 0.05;

        v.descuento = v.subtotalGeneral * descPorcentaje;
        float subtotalConDesc = v.subtotalGeneral - v.descuento;
        v.iva = subtotalConDesc * IVA_VALOR;
        v.total = round((subtotalConDesc + v.iva) * 100.0) / 100.0;

        ofstream archivoVentas(FILE_VENTAS, ios::binary | ios::app);
        archivoVentas.write(reinterpret_cast<char*>(&v), sizeof(Venta));
        archivoVentas.close();

        cout << "\n============== RESUMEN DE COMPRA =============\n";
        cout << "Subtotal: Q." << fixed << setprecision(2) << v.subtotalGeneral << endl;
        cout << "Descuento Aplicado: Q." << v.descuento << " (" << descPorcentaje * 100 << "%)\n";
        cout << "IVA (12%): Q." << v.iva << endl;
        cout << "TOTAL A PAGAR: Q." << v.total << endl;
        cout << "================================================\n";

    } catch (const exception& e) {
        cout << "[-] Error en el proceso de venta: " << e.what() << endl;
    }
}

void reporteEstadistico() {
    ifstream archivoProd(FILE_PRODUCTOS, ios::binary);
    if (!archivoProd) {
        cout << "[-] Sin datos de productos.\n";
        return;
    }

    Producto p;
    Producto menorStock;
    Producto masVendido;
    bool primero = true;

    while (archivoProd.read(reinterpret_cast<char*>(&p), sizeof(Producto))) {
        if (!p.activo) continue;
        if (primero) {
            menorStock = p;
            masVendido = p;
            primero = false;
        } else {
            if (p.stock < menorStock.stock) menorStock = p;
            if (p.ventasAcumuladas > masVendido.ventasAcumuladas) masVendido = p;
        }
    }
    archivoProd.close();

    float ventasMatriz[12][31] = {0};
    ifstream archivoVentas(FILE_VENTAS, ios::binary);
    
    int diaFiltro = validarEntero("Ingrese el día del cual desea ver las ventas totales: ");
    float totalDia = 0;

    if (archivoVentas) {
        Venta v;
        while (archivoVentas.read(reinterpret_cast<char*>(&v), sizeof(Venta))) {
            if (v.mes >= 1 && v.mes <= 12 && v.dia >= 1 && v.dia <= 31) {
                ventasMatriz[v.mes - 1][v.dia - 1] += v.total;
                if (v.dia == diaFiltro) totalDia += v.total;
            }
        }
        archivoVentas.close();
    }

    cout << "\n================ ESTADÍSTICAS GENERALES ================\n";
    if (!primero) {
        cout << "Producto con menor stock: " << menorStock.nombre << " (" << menorStock.stock << " unidades)\n";
        cout << "Producto más vendido: " << masVendido.nombre << " (" << masVendido.ventasAcumuladas << " unidades)\n";
    }
    cout << "Ventas totales en el día " << diaFiltro << ": Q." << totalDia << endl;
    
    cout << "\n--- MATRIZ DE VENTAS CONSOLIDADAS POR MES ---\n";
    for (int m = 0; m < 12; m++) {
        float acumuladoMes = 0;
        for (int d = 0; d < 31; d++) acumuladoMes += ventasMatriz[m][d];
        cout << "Mes " << setw(2) << m + 1 << ": Q." << fixed << setprecision(2) << acumuladoMes << endl;
    }
    cout << "========================================================\n";
}

void reiniciarInventario() {
    int confirmacion = validarEntero("¿ESTÁ SEGURO? Esto borrará todo. (Escriba 1234 para confirmar): ");
    if (confirmacion == 1234) {
        ofstream p(FILE_PRODUCTOS, ios::trunc);
        ofstream v(FILE_VENTAS, ios::trunc);
        p.close(); v.close();
        cout << "[+] Base de datos e inventario reiniciados por completo.\n";
    } else {
        cout << "[-] Operación cancelada.\n";
    }
}

void exportarReporteTXT() {
    try {
        ofstream txt("Reporte_Ventas_Inventario.txt");
        ifstream prod(FILE_PRODUCTOS, ios::binary);
        
        if (!txt || !prod) throw runtime_error("Error al generar archivos de exportación.");

        txt << "REPORTE EXPORTADO DE INVENTARIO ACTIVO\n";
        txt << "============================================\n";
        Producto p;
        while (prod.read(reinterpret_cast<char*>(&p), sizeof(Producto))) {
            if (p.activo) {
                txt << "Código: " << p.codigo << " | Nombre: " << p.nombre 
                    << " | Precio: Q." << p.precio << " | Stock: " << p.stock << "\n";
            }
        }
        prod.close();
        txt.close();
        cout << "[+] Reporte exportado con éxito a 'Reporte_Ventas_Inventario.txt'.\n";
    } catch (const exception& e) {
        cout << "[-] Error: " << e.what() << endl;
    }
}

int main() {
    mostrarCreador();
    int opcion;
    
    do {
        cout << "\n--- MENÚ PRINCIPAL DE GESTIÓN ---\n";
        cout << "1. Registrar Producto\n";
        cout << "2. Listar Productos Activos\n";
        cout << "3. Buscar Producto por Código\n";
        cout << "4. Buscar Producto por Nombre\n";
        cout << "5. Actualizar Stock\n";
        cout << "6. Modificar Precio\n";
        cout << "7. Eliminar / Desactivar Producto\n";
        cout << "8. Proceso de Venta Masiva\n";
        cout << "9. Reportes, Matrices y Estadísticas\n";
        cout << "10. Ordenar Inventario Avanzado\n";
        cout << "11. Exportar Reporte (.TXT)\n";
        cout << "12. Reiniciar Sistema Completo\n";
        cout << "0. Salir\n";
        
        opcion = validarEntero("Seleccione una opción: ");
        
        switch (opcion) {
            case 1: registrarProducto(); break;
            case 2: listarProductos(0, true); break;
            case 3: {
                int c = validarEntero("Código a buscar: ");
                int pos = buscarPorCodigo(c);
                if (pos != -1) cout << "[+] Producto encontrado en la posición indexada: " << pos << endl;
                else cout << "[-] No encontrado.\n";
                break;
            }
            case 4: {
                char n[50];
                cout << "Nombre exacto a buscar: ";
                cin.ignore();
                cin.getline(n, 50);
                int pos = buscarPorNombre(n);
                if (pos != -1) cout << "[+] Producto encontrado en la posición indexada: " << pos << endl;
                else cout << "[-] No encontrado.\n";
                break;
            }
            case 5: actualizarStockPrecio(1); break;
            case 6: actualizarStockPrecio(2); break;
            case 7: eliminarProducto(); break;
            case 8: crearVenta(); break;
            case 9: reporteEstadistico(); break;
            case 10: {
                cout << "1. Precio Ascendente\n2. Precio Descendente\n3. Stock Ascendente\n4. Stock Descendente\n5. Ventas Acumuladas\n";
                int crit = validarEntero("Seleccione criterio: ");
                if (crit == 1) listarProductos(1, true);
                if (crit == 2) listarProductos(1, false);
                if (crit == 3) listarProductos(2, true);
                if (crit == 4) listarProductos(2, false);
                if (crit == 5) listarProductos(3, false);
                break;
            }
            case 11: exportarReporteTXT(); break;
            case 12: reiniciarInventario(); break;
            case 0: cout << "Saliendo del sistema...\n"; break;
            default: cout << "[-] Opción inválida.\n";
        }
    } while (opcion != 0);

    return 0;
}
