#include "logic.h"

static bool is_in_menu(char *let){
    int c = toupper(let[0]);

    if (strlen(let)<1){return false;} // spännande formatering

    if(c == 'A' || c == 'L' || c == 'D' || c == 'E' || c == 'S' || c == 'P' || c == 'R' || c == 'Q' || c == '+' || c == '-' || c == '=' || c == 'O'|| c == 'C' )
    {return true;}

    else{return false;}
}

static answer_t strdup_answer_t(char* str){
    answer_t answer;
    answer.string_value=strdup(str);
    return answer;
}

static answer_t atoi_answer_t(char *str){
    answer_t answer;
    answer.int_value = atoi(str);
    return answer;
}

static char ask_question_in_menu(){
    answer_t answer = ask_question("choose your alternative:",is_in_menu,(convert_func *) strdup_answer_t);
    char* str = answer.string_value;
    char res = toupper(str[0]);
    free(str);
    return res;
}

static void print_ui_menu(){

    printf("welcome to our webstore\n"
        "here is your alternatives;\n"
        "[A]dd merchandise\n"
        "[L]ist merchandise\n"
        "[D] remove merchandise\n"
        "[E]dit merchandise\n"
        "[S]how stock\n"
        "[P] ioopm_replenish stock\n"
        "[C]reate cart\n"
        "[R]emove Cart\n"
        "[+] add to cart\n"
        "[-] remove from cart\n"
        "[=] calculate cost\n"
        "[O] ioopm_checkout\n"
        "[Q]uit\n"
        );
}

//TODO list merch, print 20 at a time

static char *ask_name(char *question){
    answer_t answer = ask_question(question, not_empty, strdup_answer_t);
    return answer.string_value;
}

static char *ask_desc(char *question){
    answer_t answer = ask_question(question, not_empty, strdup_answer_t);
    return answer.string_value;
}

static int ask_price(char *question){
    answer_t answer = ask_question(question, is_positive, atoi_answer_t);
    return answer.int_value;
}

static int ask_question_id(){
    answer_t answer = ask_question("id of cart: ", is_number, atoi_answer_t);
    return answer.int_value;
}

static size_t ask_quantity(char *question){
    answer_t answer = ask_question(question, is_positive, atoi_answer_t);
    return (size_t) answer.int_value;
}

static char *ask_shelf_place(){
    answer_t answer = ask_question("name of storage location: ", is_shelf, strdup_answer_t);
    return answer.string_value;
}

static bool yes_or_no(){ // kan döpa om till answer_yes eller yes_question så att användning med if-satser blir tydligare
    char* question = "enter y if you are sure";
    answer_t answer = ask_question(question,not_empty,strdup_answer_t);
    char* answer_char = answer.string_value;

    bool result = (answer_char[0] == 'y' || answer_char[0] == 'Y');
    free(answer.string_value);
    return result;
}



static item_t *ask_question_merch(){
    char *name = ask_name("name of merch: ");
    char *desc = ask_desc("description of merch: ");
    int price = ask_price("price of merch: ");

    return create_item(name, desc, price);
}

static item_t *ask_question_rem_merch(database_t *db){
    while(true){
        char *name = ask_name("name of merch: ");

        item_t *item = find_item(name, db);
        free(name);

        if(item != NULL){
            return item;
        }

        printf("Item not found, try again!\n");
    }
}

static int ask_question_ioopm_edit_merch(database_t *db){
    char *old_name = ask_name("name of old merch: ");
    item_t *item = find_item(old_name, db);
    free(old_name);

    if(item == NULL){
        return false;
    }

    char *name = ask_name("new name of merch: ");
    char *desc = ask_desc("new description of merch: ");
    int price = ask_price("new price of merch: ");

    if(!yes_or_no()){
        return 0;
    }


    int res = ioopm_edit_merch(item, db, name, desc, price);


    return res;
}

static int ask_question_ioopm_replenish(database_t *db){
    char *place = ask_shelf_place();
    char *name = ask_name("name of merch: ");
    size_t quantity = ask_quantity("quantity of shelf: ");

    shelf_t *new_shelf = create_shelf(place, quantity);
    item_t *item = find_item(name, db);

    if(item == NULL){
        printf("item does not exist\n");
        free_shelf(new_shelf);
        return -4;
    }
    free(name);

    int res = ioopm_replenish(item, new_shelf, db);

    if(res!=0){
        free_shelf(new_shelf);
    }

    return res;
}
static int ask_question_ioopm_add_to_cart(database_t *db){
    int id = ask_question_id();
    cart_t * cart = find_cart(id,db);

    while(cart==NULL){
        id = ask_question_id();
        cart = find_cart(id,db);
    }

    char *name = ask_name("name of merch: ");
    size_t quantity = ask_quantity("quantity of item: ");

    item_t *item = find_item(name, db);
    free(name);
    
    if (item != NULL) {
        return ioopm_add_to_cart(item, id, quantity, db);
    } else return -3;
}

static size_t calc_cost_question(database_t *db){
    int id = ask_question_id();
    
    return ioopm_calculate_cost(id, db);
}

static void ask_question_stock(database_t *db){
    char* name = ask_name("name of item");
    item_t *item = find_item(name,db);
    if (item != NULL) {
        ioopm_show_stock(item);
    }
    free(name);
}

static int ask_question_ioopm_remove_from_cart(database_t *db){
    int id = ask_question_id();
    
    cart_t * cart = find_cart(id,db);
    while(cart==NULL){
        id = ask_question_id();
        cart = find_cart(id,db);
    }

    char *name = ask_name("name of merch: ");
    size_t quantity = ask_quantity("quantity of item: ");

    item_t *item = find_item(name, db);
    free(name);

    if(!yes_or_no()){
        return 0;
    }

    return ioopm_remove_from_cart(item, id, quantity, db);
}



static void add_item_loop(database_t *db){
    int res;

    do{
        item_t *item = ask_question_merch();
        res = ioopm_add_merch(item,db);
        if(res==-1){printf("item already exists\n");}

    }while(res!=0);
}

static void remove_item_loop(database_t *db){
    int res;

    do{
        item_t *item = ask_question_rem_merch(db);
        
        if(!yes_or_no()){
            return;
        }

        res = ioopm_remove_merch(item,db);

        if(res==-1){printf("failed, item is reserved in cart\n");}
        if(res==-2){printf("Remove from shelfs failed\n");}
        if(res==-3){printf("Remove from items failed\n");}


    }while(res!=0);
}

static void ioopm_edit_merch_loop(database_t *db){
    int res;
    do{
        res = ask_question_ioopm_edit_merch(db);
        if(res==-1){printf("failed, new item already exists\n");}
    }while(res!=0);
}

static void ioopm_replenish_loop(database_t *db){
    int res;
    do{
        res = ask_question_ioopm_replenish(db);

        if(res==-1){printf("failed, quantity cannot be 0\n");}
        if(res==-2){printf("wrong merch at shelf\n");}
        if(res==-3){printf("shelf not found or quantity too smal\n");}

    }while(res!=0);
}

static void ioopm_add_to_cart_loop(database_t *db){
    int res;
    do{
        res = ask_question_ioopm_add_to_cart(db);
        if(res==-1){printf("failed, quantity bigger than available stock\n");}
        if(res==-3){printf("failed, item does not exist\n");}
    }while(res!=0);
}

static void ioopm_remove_from_cart_loop(database_t *db){
    int res;
    do{
        res = ask_question_ioopm_remove_from_cart(db);
        if(res==-1){printf("failed, cart not found\n");}
        if(res==-2){printf("failed, item not in cart\n");}
        if(res==-3){printf("failed, unvalid quantity\n");}
    }while(res!=0);
}

static void ioopm_checkout_loop(database_t *db){
    int res;

    do{
        int id = ask_question_id();
        res = ioopm_checkout(id,db);

        if(res==-1){printf("failed, cart not found\n");}
        if(res==-2){printf("remove from shelfs failed\n");}

    }while(res!=0);
}

static void ioopm_remove_cart_loop(database_t *db){
    int id = ask_question_id();

    cart_t * cart = find_cart(id,db);
     while(cart==NULL){
        id = ask_question_id();
        cart = find_cart(id,db);
    }
        
    if(!yes_or_no()){
        return;
    }

    ioopm_remove_cart(id,db);
}


static bool choose_action(char answer,database_t *db){
    if(answer=='A'){
        add_item_loop(db);
        return true;

    }
    if(answer=='L'){
        ioopm_list_merch(db);
        return true;

    }
    if(answer=='D'){
        remove_item_loop(db);
        return true;

    }
    if(answer=='E'){
        ioopm_edit_merch_loop(db);
        return true;

    }
    if(answer=='S'){
        ask_question_stock(db);
        return true;
    }
    if(answer=='P'){
        ioopm_replenish_loop(db);
        return true;

    }
    if(answer=='C'){
        int id =ask_question_id();

        if(ioopm_create_cart(id,db)==NULL){
            printf("Cart id taken\n");
        }
        
        return true;

    }
    if(answer=='R'){
        ioopm_remove_cart_loop(db);
        return true;

    }
    if(answer=='+'){
        ioopm_add_to_cart_loop(db);
        return true;

    }
    if(answer=='-'){
        ioopm_remove_from_cart_loop(db);
        return true;
    }
    if(answer=='='){
        size_t price = calc_cost_question(db);
        printf("the price of cart is %zu kr\n",price);
        return true;

    }
    if(answer=='O'){
        ioopm_checkout_loop(db);
        return true;
    }
    if(answer=='Q'){
        if(yes_or_no()) {
            return false;
        } else return true;
    }
    return true;
}

void run_webstore(){
    database_t *db = create_database();
    char answer;
    bool keep_going = true;

    while (keep_going){
    print_ui_menu();
    answer = ask_question_in_menu();
   
    keep_going = choose_action(answer,db);
    }
    database_destroy(db);
}

