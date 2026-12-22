#!/bin/sh

# proc16 4S
gbasf2 ./python/gbasf2_Yuugi.py --force -p p164S_CTRL16_1 -i /belle/collection/Data/proc16_4S_all_v1 -s light-2609-luna --cputime 1600 --basf2opt="-- --sample data --type data --energy 4S --control"

# proc16 off
gbasf2 ./python/gbasf2_Yuugi.py --force -p p16OFF_CTRL16_1 -i /belle/collection/Data/proc16_offres_all_v1 -s light-2609-luna --cputime 1600 --basf2opt="-- --sample data --type data --energy off --control"

# proc16 5S
gbasf2 ./python/gbasf2_Yuugi.py --force -p p165S_CTRL16_1 -i /belle/collection/Data/proc16_5Sscan_all_v1 -s light-2609-luna --cputime 1600 --basf2opt="-- --sample data --type data --energy 5Sscan --control"

# prompt 4S
gbasf2 ./python/gbasf2_Yuugi.py --force -p pro4S_CTRL16_1 -i /belle/collection/Data/exp30_to_exp35_all_4S_v1 -s light-2609-luna --cputime 1600 --basf2opt="-- --sample data --type data --energy 4S --control"

# prompt off
gbasf2 ./python/gbasf2_Yuugi.py --force -p proOFF_CTRL16_1 -i /belle/collection/Data/exp30_to_exp35_all_4Soffres_v1 -s light-2609-luna --cputime 1600 --basf2opt="-- --sample data --type data --energy off --control"

# PromptRel9 4S
gbasf2 ./python/gbasf2_Yuugi_without_trackscale.py --force -p p164S_CTRL16d9_2 -i /belle/collection/Data/prompt_rel9_25c_26ab_4S_all_v3 -s light-2609-luna --cputime 1600 --basf2opt="-- --sample data --type data --energy 4S --control"

# PromptRel9 off
gbasf2 ./python/gbasf2_Yuugi_without_trackscale.py --force -p p16OFF_CTRL16d9_2 -i /belle/collection/Data/prompt_rel9_25c_26ab_4S_offres_all -s light-2609-luna --cputime 1600 --basf2opt="-- --sample data --type data --energy off --control"