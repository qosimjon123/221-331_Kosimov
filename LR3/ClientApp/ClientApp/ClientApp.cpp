//#include <iostream>
//#include <string>
//
//const char* secrets[3] = {
//    "Secret_1: User1_Password123",
//    "Secret_2: User2_AdminToken_99",
//    "Secret_3: User3_CreditCard_0000"
//};
//
//void get_secret_unprotected(int id) {
//    if (id >= 0 && id < 3) {
//        std::cout << "Результат: " << secrets[id] << std::endl;
//    }
//    else {
//        std::cout << "Внимание: Запись с таким номером не найдена!" << std::endl;
//    }
//}
//
//int main() {
//    setlocale(LC_ALL, "Russian");
//    int id;
//
//    std::cout << "Введите номер записи (0-2): ";
//    std::cin >> id;
//
//    get_secret_unprotected(id);
//
//    system("pause");
//    return 0;
//}